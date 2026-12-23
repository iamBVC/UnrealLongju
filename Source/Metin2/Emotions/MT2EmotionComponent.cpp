/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/


#include "Emotions/MT2EmotionComponent.h"

#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Animation/MT2CharacterAnimInstance.h"
#include "Audio/MT2SoundPlaybackSubsystem.h"
#include "Characters/MT2CharacterAppearanceSettings.h"
#include "Characters/MT2PlayerCharacter.h"
#include "Combat/MT2CombatComponent.h"
#include "Components/MT2HealthComponent.h"
#include "Components/MT2StatusEffectComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Config/MT2PathSettings.h"
#include "Fishing/MT2FishingComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Items/MT2InventoryComponent.h"
#include "Items/Templates/MT2ItemUniqueTemplate.h"
#include "Marriage/MT2MarriageSubsystem.h"
#include "Mining/MT2MiningComponent.h"
#include "Mounts/MT2MountComponent.h"
#include "Net/UnrealNetwork.h"
#include "Player/MT2PlayerController.h"
#include "Player/MT2PlayerState.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "MT2Emotions"

namespace
{
	// cmd_emotion.cpp and CInstanceBase::ActDualEmotion.
	constexpr float MinimumPartnerDistance = 10.0f;
	constexpr float MaximumPartnerDistance = 500.0f;
	constexpr float PerformingDistance = 100.0f;
	// Not in the original: keeps a modified client from flooding everybody around.
	constexpr double EmotionInterval = 0.5;

	const TCHAR* GetRaceSuffix(EMT2CharacterRace Race)
	{
		switch (Race)
		{
		case EMT2CharacterRace::Assassin: return TEXT("assassin");
		case EMT2CharacterRace::Sura: return TEXT("sura");
		case EMT2CharacterRace::Shaman: return TEXT("shaman");
		default: return TEXT("warrior");
		}
	}

	bool IsPrimaryBody(const FMT2CharacterAppearance& Appearance)
	{
		const bool bMale = Appearance.Race == EMT2CharacterRace::Warrior || Appearance.Race == EMT2CharacterRace::Sura;
		return bMale == (Appearance.Sex == EMT2CharacterSex::Male);
	}

	bool IsRiding(const AMT2PlayerCharacter& Player)
	{
		return Player.GetMountComponent() && Player.GetMountComponent()->IsMounted();
	}

	bool IsPolymorphed(const AMT2PlayerCharacter& Player)
	{
		return Player.GetStatusEffectComponent()->HasEffectType(FMT2AffectIdentifier::FromBuiltin(EMT2BuiltinAffect::Polymorph));
	}

	void Tell(const AMT2PlayerCharacter& Player, const FText& Message)
	{
		AMT2PlayerController* Controller = Cast<AMT2PlayerController>(Player.GetController());
		if (Controller && !Message.IsEmpty()) { Controller->SendSystemChatMessage(Message.ToString()); }
	}
}

UMT2EmotionComponent::UMT2EmotionComponent()
{
	SetIsReplicatedByDefault(true);
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UMT2EmotionComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UMT2EmotionComponent, bHeld);
}

AMT2PlayerCharacter* UMT2EmotionComponent::GetPlayer() const { return Cast<AMT2PlayerCharacter>(GetOwner()); }

void UMT2EmotionComponent::RequestEmotion(EMT2Emotion Emotion)
{
	const FMT2EmotionDefinition* Definition = MT2Emotions::Find(Emotion);
	AMT2PlayerCharacter* Player = GetPlayer();
	if (!Definition || !Player || bHeld)
	{
		return;
	}
	AMT2PlayerCharacter* Partner = nullptr;
	if (Definition->HasPartner())
	{
		Partner = Cast<AMT2PlayerCharacter>(Player->GetCombatComponent()->GetSelectedTarget());
		if (!Partner || Partner == Player)
		{
			if (AMT2PlayerController* Controller = Cast<AMT2PlayerController>(Player->GetController()))
			{
				Controller->AddInfoChatLine(LOCTEXT("ChooseTarget", "Choose a target.").ToString());
			}
			return;
		}
	}
	ServerPerform(Emotion, Partner);
}

void UMT2EmotionComponent::RequestAllow(AMT2PlayerCharacter* Other) { ServerAllow(Other); }

void UMT2EmotionComponent::ServerPerform_Implementation(EMT2Emotion Emotion, AMT2PlayerCharacter* Partner)
{
	FText Reason;
	if (!TryPerform(Emotion, Partner, Reason)) { Tell(*GetPlayer(), Reason); }
}

void UMT2EmotionComponent::ServerAllow_Implementation(AMT2PlayerCharacter* Other)
{
	if (!Allow(Other))
	{
		return;
	}
	const AMT2PlayerCharacter* Player = GetPlayer();
	const AMT2PlayerState* State = Player->GetPlayerState<AMT2PlayerState>();
	const AMT2PlayerState* OtherState = Other->GetPlayerState<AMT2PlayerState>();
	if (State && OtherState)
	{
		Tell(*Player, FText::Format(LOCTEXT("Allowed", "{0} can now perform emotions with you."),
			FText::FromString(OtherState->GetCharacterName())));
		Tell(*Other, FText::Format(LOCTEXT("AllowedYou", "{0} allows you to perform emotions together."),
			FText::FromString(State->GetCharacterName())));
	}
}

bool UMT2EmotionComponent::Allow(AMT2PlayerCharacter* Other)
{
	if (!GetOwner()->HasAuthority() || !IsValid(Other) || Other == GetOwner())
	{
		return false;
	}
	for (auto It = AllowedPlayers.CreateIterator(); It; ++It) { if (!It->IsValid()) { It.RemoveCurrent(); } }
	bool bAlreadyAllowed = false;
	AllowedPlayers.Add(Other, &bAlreadyAllowed);
	return !bAlreadyAllowed;
}

bool UMT2EmotionComponent::HasAllowed(const AMT2PlayerCharacter* Other) const { return AllowedPlayers.Contains(Other); }

bool UMT2EmotionComponent::CanUseEmotions() const
{
	const AMT2PlayerCharacter* Player = GetPlayer();
	const UMT2MarriageSubsystem* Marriages = UMT2MarriageSubsystem::Get(this);
	return Player && ((Marriages && Marriages->IsOnWeddingMap(Player->GetPlayerState<AMT2PlayerState>())) ||
		Player->GetInventoryComponent()->GetWornUniqueItems().ContainsByPredicate(
			[](const UMT2ItemUniqueTemplate* Item) { return Item->bAllowsEmotions; }));
}

bool UMT2EmotionComponent::TryPerform(EMT2Emotion Emotion, AMT2PlayerCharacter* Partner, FText& OutReason)
{
	OutReason = FText::GetEmpty();
	AMT2PlayerCharacter* Player = GetPlayer();
	const FMT2EmotionDefinition* Definition = MT2Emotions::Find(Emotion);
	if (!Definition || !Player || !Player->HasAuthority() || Player->GetHealthComponent()->IsDead() || Player->IsUnableToAct() || IsPolymorphed(*Player) ||
		Player->GetFishingComponent()->IsFishing() || Player->GetMiningComponent()->IsMining())
	{
		return false;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now - LastEmotionTime < EmotionInterval)
	{
		return false;
	}
	if (IsRiding(*Player))
	{
		OutReason = LOCTEXT("Riding", "You cannot express emotions while riding.");
		return false;
	}
	if (!CanUseEmotions())
	{
		OutReason = LOCTEXT("NeedsMask", "You can only do this while wearing an Emotion Mask.");
		return false;
	}
	if (!Definition->HasPartner())
	{
		Partner = nullptr;
	}
	else if (!IsValid(Partner) || Partner == Player || Partner->GetHealthComponent()->IsDead() || Partner->IsInvisible())
	{
		OutReason = LOCTEXT("NoSuchPlayer", "There is no such person.");
		return false;
	}
	else if (!CanPartnerWith(*Definition, *Partner, OutReason))
	{
		return false;
	}

	LastEmotionTime = Now;
	Player->GetCombatComponent()->StopBasicAttackLoop();
	Player->GetCharacterMovement()->StopMovementImmediately();
	float Yaw = Player->GetActorRotation().Yaw;
	if (Partner)
	{
		// Who takes part once can be asked back.
		Allow(Partner);
		Partner->GetCombatComponent()->StopBasicAttackLoop();
		Partner->GetCharacterMovement()->StopMovementImmediately();
		const FVector FromPartner = (Player->GetActorLocation() - Partner->GetActorLocation()).GetSafeNormal2D();
		Yaw = (-FromPartner).Rotation().Yaw;
		// Refused inside walls; the emotion then starts from where the players are.
		FVector Location = Partner->GetActorLocation() + FromPartner * PerformingDistance;
		Location.Z = Player->GetActorLocation().Z;
		Player->TeleportTo(Location, FRotator(0.0, Yaw, 0.0));
		if (Definition->bHoldsPlayers)
		{
			const UAnimSequence* Animation = FindEmotionAnimation(*Definition, *Player, Partner, true);
			const float Duration = Animation ? Animation->GetPlayLength() : 0.0f;
			Hold(Duration);
			Partner->GetEmotionComponent()->Hold(Duration);
		}
	}
	MulticastPerform(Emotion, Partner, Yaw);
	return true;
}

bool UMT2EmotionComponent::CanPartnerWith(
	const FMT2EmotionDefinition& Emotion, AMT2PlayerCharacter& Partner, FText& OutReason) const
{
	const AMT2PlayerCharacter* Player = GetPlayer();
	const AMT2PlayerState* State = Player->GetPlayerState<AMT2PlayerState>();
	const AMT2PlayerState* PartnerState = Partner.GetPlayerState<AMT2PlayerState>();
	if (!State || !PartnerState || Partner.IsUnableToAct() || IsPolymorphed(Partner) ||
		Partner.GetFishingComponent()->IsFishing() || Partner.GetMiningComponent()->IsMining())
	{
		OutReason = LOCTEXT("PartnerBusy", "This player cannot do that now.");
		return false;
	}
	if (IsRiding(Partner))
	{
		OutReason = LOCTEXT("PartnerRiding", "You cannot express emotions with a riding player.");
		return false;
	}
	const float Distance = FVector::Dist2D(Player->GetActorLocation(), Partner.GetActorLocation());
	if (Distance < MinimumPartnerDistance)
	{
		OutReason = LOCTEXT("TooNear", "You are too near.");
		return false;
	}
	if (Distance > MaximumPartnerDistance)
	{
		OutReason = LOCTEXT("TooFar", "You are too far away.");
		return false;
	}
	if (Emotion.bNeedsOppositeSex && State->GetCharacterAppearance().Sex == PartnerState->GetCharacterAppearance().Sex)
	{
		OutReason = LOCTEXT("OppositeSex", "This is only possible with a player of the opposite sex.");
		return false;
	}
	UMT2MarriageSubsystem* Marriages = UMT2MarriageSubsystem::Get(this);
	const bool bSpouses = Marriages && Marriages->IsMarried(State) && Marriages->FindSpouse(State) == PartnerState;
	if (!bSpouses && !Partner.GetEmotionComponent()->HasAllowed(Player))
	{
		OutReason = LOCTEXT("Consent", "This is only possible by mutual consent.");
		return false;
	}
	return true;
}

void UMT2EmotionComponent::Hold(float Seconds)
{
	bHeld = Seconds > 0.0f;
	if (bHeld)
	{
		GetWorld()->GetTimerManager().SetTimer(HoldTimer, this, &UMT2EmotionComponent::Release, Seconds, false);
	}
}

void UMT2EmotionComponent::Release() { bHeld = false; }

UAnimSequence* UMT2EmotionComponent::FindAnimation(const AMT2PlayerCharacter& Player, FName Action, int32 Variant)
{
	// Read from the profile: servers have no live animation instance.
	const AMT2PlayerState* State = Player.GetPlayerState<AMT2PlayerState>();
	const FMT2CharacterAnimationProfile* Profile = State ? GetDefault<UMT2CharacterAppearanceSettings>()->FindAnimationProfile(
		State->GetCharacterAppearance().Race, State->GetCharacterAppearance().Sex) : nullptr;
	const UClass* Class = Profile ? Profile->AnimInstanceClass.LoadSynchronous() : nullptr;
	const UMT2CharacterAnimInstance* Defaults = Class ? Cast<UMT2CharacterAnimInstance>(Class->GetDefaultObject()) : nullptr;
	return Defaults ? Defaults->GetAnimation(TEXT("action"), Action, Variant) : nullptr;
}

UAnimSequence* UMT2EmotionComponent::FindEmotionAnimation(
	const FMT2EmotionDefinition& Emotion, const AMT2PlayerCharacter& Player, const AMT2PlayerCharacter* Partner, bool bStartedByPlayer)
{
	FString Action = bStartedByPlayer ? Emotion.Action : Emotion.PartnerAction;
	if (Emotion.IsKiss())
	{
		const AMT2PlayerState* PartnerState = Partner ? Partner->GetPlayerState<AMT2PlayerState>() : nullptr;
		Action += GetRaceSuffix(PartnerState ? PartnerState->GetCharacterAppearance().Race : EMT2CharacterRace::Warrior);
	}
	return FindAnimation(Player, FName(*Action), Emotion.Variant);
}

void UMT2EmotionComponent::MulticastPerform_Implementation(EMT2Emotion Emotion, AMT2PlayerCharacter* Partner, float Yaw)
{
	AMT2PlayerCharacter* Player = GetPlayer();
	const FMT2EmotionDefinition* Definition = MT2Emotions::Find(Emotion);
	if (!Player || !Definition)
	{
		return;
	}
	// Players own their rotation, so every machine turns them.
	if (Definition->HasPartner())
	{
		Player->SetActorRotation(FRotator(0.0, Yaw, 0.0));
		if (Partner) { Partner->SetActorRotation(FRotator(0.0, Yaw + 180.0, 0.0)); }
	}
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	Play(FindEmotionAnimation(*Definition, *Player, Partner, true));
	if (Partner) { Partner->GetEmotionComponent()->Play(FindEmotionAnimation(*Definition, *Partner, Player, false)); }
	PlaySound(Emotion);
}

void UMT2EmotionComponent::Play(UAnimSequence* Animation)
{
	const AMT2PlayerCharacter* Player = GetPlayer();
	UAnimInstance* AnimInstance = Player->GetMesh() ? Player->GetMesh()->GetAnimInstance() : nullptr;
	if (!Animation || !AnimInstance)
	{
		return;
	}
	Player->GetCharacterMovement()->StopMovementImmediately();
	Animation->bEnableRootMotion = false;
	Animation->RootMotionRootLock = ERootMotionRootLock::RefPose;
	Animation->bForceRootLock = false;
	Montage = AnimInstance->PlaySlotAnimationAsDynamicMontage(Animation, TEXT("DefaultSlot"), 0.2f, 0.2f);
	SetComponentTickEnabled(Montage.IsValid());
}

void UMT2EmotionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	const AMT2PlayerCharacter* Player = GetPlayer();
	UAnimInstance* AnimInstance = Player && Player->GetMesh() ? Player->GetMesh()->GetAnimInstance() : nullptr;
	const bool bPlaying = AnimInstance && Montage.IsValid() && AnimInstance->Montage_IsPlaying(Montage.Get());
	// Walking away ends the emotion.
	if (bPlaying && !bHeld && Player->GetVelocity().SizeSquared2D() > FMath::Square(10.0f))
	{
		AnimInstance->Montage_Stop(0.2f, Montage.Get());
		GetWorld()->GetTimerManager().ClearTimer(SoundTimer);
		SetComponentTickEnabled(false);
	}
	else if (!bPlaying)
	{
		SetComponentTickEnabled(false);
	}
}

void UMT2EmotionComponent::PlaySound(EMT2Emotion Emotion)
{
	const AMT2PlayerState* State = GetPlayer()->GetPlayerState<AMT2PlayerState>();
	if (!State)
	{
		return;
	}
	const FMT2CharacterAppearance& Appearance = State->GetCharacterAppearance();
	const bool bPrimary = IsPrimaryBody(Appearance);
	const FString Race = GetRaceSuffix(Appearance.Race);
	FString Folder = TEXT("pc/warrior");
	FString Sound;
	float Delay = 0.0f;
	// Usual times of the original action/*.mss files, which differ by a few hundredths between races.
	switch (Emotion)
	{
	case EMT2Emotion::Clap: Sound = TEXT("clap"); Delay = 0.4f; break;
	case EMT2Emotion::Kiss: Sound = TEXT("kiss3"); Delay = 0.56f; break;
	case EMT2Emotion::FrenchKiss: Sound = TEXT("kiss2"); Delay = 1.48f; break;
	case EMT2Emotion::Slap: Sound = TEXT("slap"); Delay = 0.55f; break;
	case EMT2Emotion::Cheers1:
	case EMT2Emotion::Cheers2:
	{
		const TCHAR* Number = Emotion == EMT2Emotion::Cheers1 ? TEXT("1") : TEXT("2");
		Delay = 0.28f;
		Folder = (bPrimary ? TEXT("pc/") : TEXT("pc2/")) + Race;
		if (bPrimary) { Sound = FString(TEXT("cheers")) + Number; break; }
		// The original files of the two other bodies are swapped.
		const TCHAR* Prefix = Appearance.Race == EMT2CharacterRace::Warrior ? TEXT("a") :
			Appearance.Race == EMT2CharacterRace::Assassin ? TEXT("w") :
			Appearance.Race == EMT2CharacterRace::Sura ? TEXT("sura") : TEXT("su");
		Sound = FString::Printf(TEXT("%s_cheer%s"), Prefix, Number);
		break;
	}
	default: return;
	}
	const FString Path = UMT2PathSettings::Format(TEXT("EmotionSound"), TEXT("%s%s%s"), Folder, Sound, Sound);
	GetWorld()->GetTimerManager().SetTimer(SoundTimer, FTimerDelegate::CreateWeakLambda(this, [this, Path]
	{
		if (USoundBase* Loaded = LoadObject<USoundBase>(nullptr, *Path))
		{
			UMT2SoundPlaybackSubsystem::PlayExclusiveAtLocation(this, Loaded, GetOwner()->GetActorLocation());
		}
	}), Delay, false);
}

#undef LOCTEXT_NAMESPACE
