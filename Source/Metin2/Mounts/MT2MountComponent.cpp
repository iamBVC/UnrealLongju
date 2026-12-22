/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "Mounts/MT2MountComponent.h"

#include "Config/MT2GameplaySettings.h"
#include "Characters/MT2PlayerCharacter.h"
#include "Components/MT2HealthComponent.h"
#include "Components/MT2MovementSpeedComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Equipment/MT2EquipmentComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Items/MT2InventoryComponent.h"
#include "Items/MT2ItemUtils.h"
#include "Items/Templates/MT2ItemUniqueSpecialRideTemplate.h"
#include "Items/Use/MT2HorseBookItemTemplate.h"
#include "Mounts/MT2MountDefinition.h"
#include "Mounts/MT2HorseProgressionComponent.h"
#include "Player/MT2PlayerController.h"
#include "Player/MT2PlayerState.h"
#include "Quests/MT2QuestTableAsset.h"
#include "World/MT2PlayerTravel.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

UMT2MountComponent::UMT2MountComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UMT2MountComponent::BeginPlay()
{
	Super::BeginPlay();
	if (const AMT2PlayerCharacter* Character = GetPlayerCharacter(); Character && Character->GetMesh())
	{
		StandingMeshTransform = Character->GetMesh()->GetRelativeTransform();
		if (const UCharacterMovementComponent* Movement = Character->GetCharacterMovement())
		{
			StandingNetworkSmoothingMode = static_cast<uint8>(Movement->NetworkSmoothingMode);
		}
	}
	ApplyMountedState();
}

void UMT2MountComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(MountExpiryTimer);
	}
	if (MountMeshComponent)
	{
		MountMeshComponent->DestroyComponent();
		MountMeshComponent = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

void UMT2MountComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UMT2MountComponent, bMounted);
	DOREPLIFETIME(UMT2MountComponent, MountDefinition);
	DOREPLIFETIME(UMT2MountComponent, MountedKind);
}

bool UMT2MountComponent::CanAttackWhileMounted() const
{
	const UMT2MountDefinition* Definition = MountDefinition.Get();
	if (bMounted && MountedKind == EMT2MountKind::Horse)
	{
		const AMT2PlayerCharacter* Character = GetPlayerCharacter();
		const AMT2PlayerState* State = Character ? Character->GetPlayerState<AMT2PlayerState>() : nullptr;
		const UMT2HorseProgressionComponent* Horse = State ? State->GetHorseProgressionComponent() : nullptr;
		return Horse && Horse->GetGrade() >= FMath::Max(UMT2GameplaySettings::Get().HorseCombatGrade, 1);
	}
	return !bMounted || (Definition && Definition->bCanAttack);
}

bool UMT2MountComponent::CanUseHorseSkills() const
{
	const UMT2MountDefinition* Definition = MountDefinition.Get();
	if (bMounted && MountedKind == EMT2MountKind::Horse)
	{
		const AMT2PlayerCharacter* Character = GetPlayerCharacter();
		const AMT2PlayerState* State = Character ? Character->GetPlayerState<AMT2PlayerState>() : nullptr;
		const UMT2HorseProgressionComponent* Horse = State ? State->GetHorseProgressionComponent() : nullptr;
		return Horse && Horse->GetGrade() >= FMath::Max(UMT2GameplaySettings::Get().HorseSkillGrade, 1);
	}
	if (!bMounted || !Definition || !Definition->bCanUseHorseSkills)
	{
		return false;
	}
	// Special mounts only lend their body: the skills still need the rider's military horse.
	const AMT2PlayerCharacter* Character = GetPlayerCharacter();
	const AMT2PlayerState* State = Character ? Character->GetPlayerState<AMT2PlayerState>() : nullptr;
	const UMT2HorseProgressionComponent* Horse = State ? State->GetHorseProgressionComponent() : nullptr;
	return Horse && Horse->GetGrade() >= FMath::Max(UMT2GameplaySettings::Get().HorseSkillGrade, 1);
}

int32 UMT2MountComponent::GetCalledSpecialMountVnum() const
{
	const UMT2MountDefinition* Definition = MountDefinition.Get();
	return bMounted && MountedKind == EMT2MountKind::SpecialMount && Definition ? Definition->Vnum : 0;
}

int32 UMT2MountComponent::GetCalledSpecialMountRemainingSeconds() const
{
	const UWorld* World = GetWorld();
	return bMounted && MountedKind == EMT2MountKind::SpecialMount && World
		? FMath::Max(FMath::CeilToInt(World->GetTimerManager().GetTimerRemaining(MountExpiryTimer)), 0) : 0;
}

bool UMT2MountComponent::Mount(UMT2MountDefinition* Definition, int32 DurationSeconds)
{
	AMT2PlayerCharacter* Character = GetPlayerCharacter();
	if (!Character || !Character->HasAuthority() || Character->IsUnableToAct() || !Definition || Definition->Mesh.IsNull() ||
		(Character->GetHealthComponent() && Character->GetHealthComponent()->IsDead()))
	{
		return false;
	}
	AMT2PlayerState* PlayerState = Character->GetPlayerState<AMT2PlayerState>();
	UMT2HorseProgressionComponent* Horse = PlayerState ? PlayerState->GetHorseProgressionComponent() : nullptr;
	if (Definition->MountKind == EMT2MountKind::Horse &&
		(!Horse || Horse->GetLevel() <= 0 || Horse->IsDead() || Horse->GetStamina() <= 0 ||
		 PlayerState->GetCharacterLevel() < Horse->GetMinimumRiderLevel() || !Horse->SetRiding(true)))
	{
		return false;
	}
	MountDefinition = Definition;
	MountedKind = Definition->MountKind;
	bMounted = true;
	ApplyMountedState();
	OnMountedStateChanged.Broadcast(true);
	GetWorld()->GetTimerManager().ClearTimer(MountExpiryTimer);
	if (DurationSeconds > 0)
	{
		GetWorld()->GetTimerManager().SetTimer(
			MountExpiryTimer, this, &UMT2MountComponent::ForceDismount,
			static_cast<float>(DurationSeconds), false);
	}
	return true;
}

void UMT2MountComponent::ServerDismount_Implementation()
{
	Dismount();
}

void UMT2MountComponent::ServerToggleSpecialMount_Implementation()
{
	const AMT2PlayerCharacter* Character = GetPlayerCharacter();
	if (!Character || Character->IsUnableToAct() ||
		(Character->GetHealthComponent() && Character->GetHealthComponent()->IsDead()))
	{
		return;
	}
	if (bMounted)
	{
		Dismount();
		return;
	}
	// A seal can still be worn after a death with a full bag, or on leaving a map that forbids it.
	SyncWornSeal();
	if (bMounted)
	{
		return;
	}
	if (HasCalledHorse())
	{
		ServerToggleHorse_Implementation();
		return;
	}
	UMT2InventoryComponent* Inventory = Character->GetInventoryComponent();
	for (int32 SlotIndex = 0; Inventory && SlotIndex < Inventory->GetSlots().Num(); ++SlotIndex)
	{
		const UMT2ItemTemplate* Template = Inventory->GetTemplateAtSlot(SlotIndex);
		if (Cast<UMT2ItemUniqueSpecialRideTemplate>(Template))
		{
			const int32 WearPosition = Inventory->GetWearPosition(Template->Vnum);
			if (Inventory->GetEquipment().IsValidIndex(WearPosition) && Inventory->GetEquipment()[WearPosition].IsEmpty())
			{
				Inventory->EquipItemFromSlot(SlotIndex);
				return;
			}
		}
		else if (Cast<UMT2MountItemTemplate>(Template) && !Cast<UMT2HorseBookItemTemplate>(Template))
		{
			Inventory->UseItem(SlotIndex);
			return;
		}
	}
	Notify(TEXT("Summon your horse first."));
}

void UMT2MountComponent::ServerToggleHorse_Implementation()
{
	if (bMounted)
	{
		if (MountedKind == EMT2MountKind::Horse)
		{
			ForceDismount();
		}
		else
		{
			Notify(TEXT("You are already riding."));
		}
		return;
	}
	if (UMT2MountDefinition* Definition = CalledHorseDefinition.LoadSynchronous())
	{
		Mount(Definition);
	}
}

bool UMT2MountComponent::CallSpecialMount(
	UMT2MountDefinition* Definition, int32 DurationSeconds, const FMT2ItemApply& Bonus)
{
	if (!Definition || Definition->MountKind != EMT2MountKind::SpecialMount || bMounted)
	{
		return false;
	}
	const FMT2ItemApply PreviousBonus = SpecialMountBonus;
	SpecialMountBonus = Bonus;
	if (!Mount(Definition, FMath::Max(DurationSeconds, 0)))
	{
		SpecialMountBonus = PreviousBonus;
		return false;
	}
	// The horse walking along is sent away, as in the original.
	CalledHorseDefinition.Reset();
	return true;
}

bool UMT2MountComponent::Notify(const TCHAR* Message) const
{
	const AMT2PlayerCharacter* Character = GetPlayerCharacter();
	if (auto* Controller = Character ? Cast<AMT2PlayerController>(Character->GetController()) : nullptr)
	{
		Controller->SendSystemChatMessage(Message);
	}
	return false;
}

bool UMT2MountComponent::IsMapBlocked() const
{
	const AMT2PlayerCharacter* Character = GetPlayerCharacter();
	const FMT2QuestMapDefinition* Map = Character ? MT2PlayerTravel::FindCurrentMap(*Character) : nullptr;
	return Map && UMT2GameplaySettings::Get().SpecialMountBlockedMaps.Contains(Map->MapIndex);
}

bool UMT2MountComponent::CanUseSeal() const
{
	const AMT2PlayerCharacter* Character = GetPlayerCharacter();
	if (!Character || Character->IsUnableToAct() ||
		(Character->GetHealthComponent() && Character->GetHealthComponent()->IsDead()))
	{
		return false;
	}
	if (bMounted) return Notify(TEXT("You are already riding."));
	if (Character->IsPolymorphed()) return Notify(TEXT("You cannot ride while transformed."));
	if (IsMapBlocked()) return Notify(TEXT("You cannot ride here."));
	return true;
}

const UMT2ItemUniqueSpecialRideTemplate* UMT2MountComponent::FindWornSeal(int32* OutWearPosition) const
{
	const AMT2PlayerCharacter* Character = GetPlayerCharacter();
	const UMT2InventoryComponent* Inventory = Character ? Character->GetInventoryComponent() : nullptr;
	for (int32 Index = 0; Inventory && Index < Inventory->GetEquipment().Num(); ++Index)
	{
		const int32 Vnum = Inventory->GetEquipment()[Index].Vnum;
		if (const auto* Seal = Vnum > 0
			? Cast<UMT2ItemUniqueSpecialRideTemplate>(MT2ItemUtils::ResolveTemplate(this, Vnum)) : nullptr)
		{
			if (OutWearPosition) *OutWearPosition = Index;
			return Seal;
		}
	}
	return nullptr;
}

void UMT2MountComponent::SyncWornSeal()
{
	const AMT2PlayerCharacter* Character = GetPlayerCharacter();
	if (!Character || !Character->HasAuthority())
	{
		return;
	}
	const UMT2ItemUniqueSpecialRideTemplate* Seal = FindWornSeal();
	if (RiddenSeal && RiddenSeal != Seal)
	{
		ForceDismount();
	}
	if (!Seal || bMounted || Character->IsPolymorphed() || IsMapBlocked())
	{
		return;
	}
	// The seal wears out by itself, so the ride has no duration of its own.
	if (CallSpecialMount(Seal->MountDefinition.LoadSynchronous(), 0, Seal->MountBonus))
	{
		RiddenSeal = Seal;
	}
}

TArray<FMT2ItemApply> UMT2MountComponent::GetRiderBonuses() const
{
	TArray<FMT2ItemApply> Result;
	if (!bMounted || MountedKind != EMT2MountKind::SpecialMount)
	{
		return Result;
	}
	if (SpecialMountBonus.Value != 0)
	{
		Result.Add(SpecialMountBonus);
	}
	if (const UMT2MountDefinition* Definition = MountDefinition.Get(); Definition && Definition->MovementSpeedBonus != 0)
	{
		FMT2ItemApply& Speed = Result.AddDefaulted_GetRef();
		Speed.Type = EMT2ItemBonusType::MovementSpeed;
		Speed.Value = Definition->MovementSpeedBonus;
	}
	return Result;
}

bool UMT2MountComponent::Dismount()
{
	int32 WearPosition = INDEX_NONE;
	if (bMounted && RiddenSeal && FindWornSeal(&WearPosition))
	{
		// Taking the seal off ends the ride through SyncWornSeal.
		if (!GetPlayerCharacter()->GetInventoryComponent()->UnequipItem(WearPosition))
		{
			return Notify(TEXT("There is not enough space in your inventory."));
		}
	}
	ForceDismount();
	return true;
}

void UMT2MountComponent::SetCalledHorse(UMT2MountDefinition* Definition)
{
	if (GetOwner() && GetOwner()->HasAuthority() &&
		(!Definition || Definition->MountKind == EMT2MountKind::Horse))
	{
		CalledHorseDefinition = Definition;
	}
}

void UMT2MountComponent::ForceDismount()
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || !bMounted)
	{
		return;
	}
	if (MountedKind == EMT2MountKind::Horse)
	{
		AMT2PlayerCharacter* Character = GetPlayerCharacter();
		AMT2PlayerState* State = Character ? Character->GetPlayerState<AMT2PlayerState>() : nullptr;
		if (UMT2HorseProgressionComponent* Horse = State ? State->GetHorseProgressionComponent() : nullptr)
		{
			Horse->SetRiding(false);
		}
	}
	bMounted = false;
	MountDefinition.Reset();
	SpecialMountBonus = FMT2ItemApply();
	RiddenSeal = nullptr;
	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(MountExpiryTimer);
	}
	ApplyMountedState();
	OnMountedStateChanged.Broadcast(false);
}

void UMT2MountComponent::OnRep_MountedState()
{
	ApplyMountedState();
	OnMountedStateChanged.Broadcast(bMounted);
}

void UMT2MountComponent::EnsureVisualComponent()
{
	AMT2PlayerCharacter* Character = GetPlayerCharacter();
	if (MountMeshComponent || !Character || Character->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	MountMeshComponent = NewObject<USkeletalMeshComponent>(Character, TEXT("MountMeshComponent"));
	MountMeshComponent->SetupAttachment(Character->GetRootComponent());
	MountMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	MountMeshComponent->SetGenerateOverlapEvents(false);
	MountMeshComponent->SetCanEverAffectNavigation(false);
	MountMeshComponent->RegisterComponent();
}

void UMT2MountComponent::ApplyMountedState()
{
	AMT2PlayerCharacter* Character = GetPlayerCharacter();
	if (!Character)
	{
		return;
	}
	UMT2MountDefinition* Definition = bMounted ? MountDefinition.LoadSynchronous() : nullptr;
	if (bMounted && !Definition)
	{
		return;
	}
	EnsureVisualComponent();
	USkeletalMeshComponent* RiderMesh = Character->GetMesh();
	if (UCharacterMovementComponent* CharacterMovement = Character->GetCharacterMovement();
		CharacterMovement && Character->GetLocalRole() == ROLE_SimulatedProxy)
	{
		// CharacterMovement's simulated-proxy smoothing writes directly to the inherited mesh every
		// frame. Once that mesh is saddle-attached it overwrites the rider-relative rotation, which
		// is why only remote riders appeared rotated. Restore the project's normal mode on dismount.
		CharacterMovement->NetworkSmoothingMode = bMounted
			? ENetworkSmoothingMode::Disabled
			: static_cast<ENetworkSmoothingMode>(StandingNetworkSmoothingMode);
	}
	if (!bMounted && RiderMesh)
	{
		// Detach before hiding/clearing the mount. The rider is a mount child while riding, so
		// propagating the mount's hidden state first also made the player mesh stay invisible.
		RiderMesh->AttachToComponent(
			Character->GetRootComponent(), FAttachmentTransformRules::KeepWorldTransform);
		RiderMesh->SetRelativeTransform(StandingMeshTransform);
	}
	if (MountMeshComponent)
	{
		MountMeshComponent->SetVisibility(bMounted, false);
		MountMeshComponent->SetComponentTickEnabled(bMounted);
		MountMeshComponent->SetSkeletalMesh(bMounted ? Definition->Mesh.LoadSynchronous() : nullptr);
		FTransform MountTransform = bMounted
			? Definition->MountRelativeTransform : FTransform::Identity;
		if (bMounted && MountMeshComponent->GetSkeletalMeshAsset() && Character->GetCapsuleComponent())
		{
			// The old client gives horse and rider the exact same ground-level world position. UE's
			// character origin is at the capsule center, so derive the equivalent position from the
			// imported mesh bounds instead of carrying the mob Blueprint's unrelated capsule offset.
			const FTransform VisualTransform(
				MountTransform.GetRotation(), FVector::ZeroVector, MountTransform.GetScale3D());
			const FBox VisualBounds = MountMeshComponent->GetSkeletalMeshAsset()
				->GetBounds().GetBox().TransformBy(VisualTransform);
			if (VisualBounds.IsValid)
			{
				FVector Location = MountTransform.GetLocation();
				Location.Z = -Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()
					- VisualBounds.Min.Z;
				MountTransform.SetLocation(Location);
			}
		}
		MountMeshComponent->SetRelativeTransform(MountTransform);
		MountMeshComponent->SetAnimInstanceClass(
			bMounted ? Definition->AnimationClass.LoadSynchronous() : nullptr);
	}
	if (RiderMesh)
	{
		static const FName SaddleBone(TEXT("saddle"));
		if (bMounted && MountMeshComponent && MountMeshComponent->DoesSocketExist(SaddleBone))
		{
			// Original client: __AttachHorseSaddle attaches PART_MAIN directly to the horse's
			// "saddle" bone. The bone animation supplies the correct rider height and motion.
			RiderMesh->AttachToComponent(
				MountMeshComponent,
				FAttachmentTransformRules::SnapToTargetNotIncludingScale,
				SaddleBone);
			FTransform RiderTransform = Definition->RiderRelativeTransform;
			RiderTransform.SetScale3D(
				Definition->RiderRelativeTransform.GetScale3D() * StandingMeshTransform.GetScale3D());
			RiderMesh->SetRelativeTransform(RiderTransform);
		}
		else if (bMounted)
		{
			RiderMesh->AttachToComponent(
				Character->GetRootComponent(), FAttachmentTransformRules::KeepWorldTransform);
			RiderMesh->SetRelativeTransform(StandingMeshTransform);
		}
	}
	if (UMT2MovementSpeedComponent* Movement = Character->GetMovementSpeedComponent())
	{
		// Definitions created before mount speed import was added serialized the old 1.0 default.
		// Keep those assets useful without forcing a full item reimport; new assets use mob_proto.
		const float MountedSpeedMultiplier = Definition &&
			!FMath::IsNearlyEqual(Definition->MovementSpeedMultiplier, 1.0f)
			? Definition->MovementSpeedMultiplier : 1.5f;
		Movement->SetExternalSpeedMultiplier(
			bMounted ? FMath::Max(MountedSpeedMultiplier, 0.01f) : 1.0f);
	}
	const UMT2EquipmentComponent* Equipment = Character->GetEquipmentComponent();
	Character->SetWeaponAnimationSet(
		Equipment ? Equipment->GetEquippedWeaponSubType() : EMT2WeaponSubType::None, bMounted);
	Character->RefreshDerivedStatsForMount();
	if (Character->HasAuthority())
	{
		Character->ForceNetUpdate();
	}
}

AMT2PlayerCharacter* UMT2MountComponent::GetPlayerCharacter() const
{
	return Cast<AMT2PlayerCharacter>(GetOwner());
}
