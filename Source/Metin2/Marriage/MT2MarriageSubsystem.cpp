/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/


#include "Marriage/MT2MarriageSubsystem.h"

#include "Characters/MT2PlayerCharacter.h"
#include "Components/MT2ManaComponent.h"
#include "Config/MT2GameplaySettings.h"
#include "Dom/JsonObject.h"
#include "Dungeons/MT2DungeonSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Game/MT2GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "Items/MT2InventoryComponent.h"
#include "Items/Templates/MT2ItemUniqueTemplate.h"
#include "Marriage/MT2MarriageComponent.h"
#include "Persistence/MT2PersistenceBackend.h"
#include "Persistence/MT2PersistenceComponent.h"
#include "Persistence/MT2PersistenceManager.h"
#include "Player/MT2PlayerController.h"
#include "Player/MT2PlayerState.h"
#include "Quests/MT2QuestNode.h"
#include "Quests/MT2QuestTableAsset.h"
#include "Quests/MT2QuestTypes.h"
#include "Server/MT2ServerRuntimeSubsystem.h"
#include "TimerManager.h"
#include "World/MT2PlayerTravel.h"

DEFINE_LOG_CATEGORY_STATIC(LogMT2Marriage, Log, All);

namespace
{
	// The original server checks couples and ends weddings with the same five seconds.
	constexpr float TickSeconds = 5.0f;

	TSharedRef<FJsonObject> MakeMessage(const TCHAR* Type, const FString& CharacterId = FString())
	{
		TSharedRef<FJsonObject> Message = MakeShared<FJsonObject>();
		Message->SetStringField(TEXT("type"), Type);
		if (!CharacterId.IsEmpty())
		{
			Message->SetStringField(TEXT("character_id"), CharacterId);
		}
		return Message;
	}

	FString ReadString(const FJsonObject& Object, const TCHAR* Name)
	{
		FString Value;
		Object.TryGetStringField(Name, Value);
		return Value;
	}

	void Tell(const APlayerState* State, const TCHAR* Message)
	{
		AMT2PlayerController* Controller = State ? Cast<AMT2PlayerController>(State->GetPlayerController()) : nullptr;
		if (Controller)
		{
			Controller->SendSystemChatMessage(Message);
		}
	}

	AMT2PlayerCharacter* GetCharacter(const AMT2PlayerState* State)
	{
		return State ? Cast<AMT2PlayerCharacter>(State->GetPawn()) : nullptr;
	}

	void WriteReturnPlace(const AMT2PlayerState& State, FJsonObject& Object)
	{
		const AMT2PlayerCharacter* Character = GetCharacter(&State);
		const FMT2QuestMapDefinition* Map = Character ? MT2PlayerTravel::FindCurrentMap(*Character) : nullptr;
		if (!Map || Map->MapIndex == UMT2GameplaySettings::Get().WeddingMapIndex)
		{
			return;
		}
		const FVector2D Position = Map->ToGlobalPosition(FVector2D(Character->GetActorLocation()));
		Object.SetNumberField(TEXT("return_map"), Map->MapIndex);
		Object.SetNumberField(TEXT("return_x"), Position.X);
		Object.SetNumberField(TEXT("return_y"), Position.Y);
	}

	void AddGuest(FMT2Wedding& Wedding, const FString& CharacterId, const FJsonObject& Object)
	{
		FMT2WeddingGuest* Guest = Wedding.Guests.FindByPredicate(
			[&](const FMT2WeddingGuest& Entry) { return Entry.CharacterId == CharacterId; });
		if (!Guest)
		{
			Guest = &Wedding.Guests.AddDefaulted_GetRef();
			Guest->CharacterId = CharacterId;
		}
		if (int32 MapIndex = 0; Object.TryGetNumberField(TEXT("return_map"), MapIndex) && MapIndex > 0)
		{
			Guest->ReturnMapIndex = MapIndex;
			Object.TryGetNumberField(TEXT("return_x"), Guest->ReturnPosition.X);
			Object.TryGetNumberField(TEXT("return_y"), Guest->ReturnPosition.Y);
		}
	}

	const FMT2QuestMapDefinition* FindMap(int32 MapIndex)
	{
		const UMT2QuestTableAsset* Tables = MapIndex > 0
			? LoadObject<UMT2QuestTableAsset>(nullptr, UMT2QuestTableAsset::GetAssetPath()) : nullptr;
		return Tables ? Tables->FindMapByIndex(MapIndex) : nullptr;
	}

	bool WearsLovebirdFeather(const AMT2PlayerCharacter* Character)
	{
		return Character && Character->GetInventoryComponent()->GetWornUniqueItems().ContainsByPredicate(
			[](const UMT2ItemUniqueTemplate* Item) { return Item->bLovebirdFeather; });
	}
}

UMT2MarriageSubsystem* UMT2MarriageSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UMT2MarriageSubsystem>() : nullptr;
}

FString UMT2MarriageSubsystem::GetCharacterId(const AMT2PlayerState* State)
{
	const UMT2PersistenceComponent* Persistence = State ? State->GetPersistenceComponent() : nullptr;
	const FString Id = Persistence ? Persistence->GetEntityId() : FString();
	return !Id.IsEmpty() ? Id : State ? State->GetCharacterName() : FString();
}

void UMT2MarriageSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	GetGameInstance()->GetTimerManager().SetTimer(TickTimer, this, &UMT2MarriageSubsystem::Tick, TickSeconds, true);
}

void UMT2MarriageSubsystem::Deinitialize()
{
	if (GetGameInstance())
	{
		GetGameInstance()->GetTimerManager().ClearTimer(TickTimer);
		GetGameInstance()->GetTimerManager().ClearTimer(LeaveTimer);
	}
	Super::Deinitialize();
}

UMT2ServerRuntimeSubsystem* UMT2MarriageSubsystem::GetRuntime() const
{
	return GetGameInstance() ? GetGameInstance()->GetSubsystem<UMT2ServerRuntimeSubsystem>() : nullptr;
}

FMT2PersistenceBackend* UMT2MarriageSubsystem::GetStore() const
{
	const UMT2PersistenceManager* Manager = GetGameInstance()
		? GetGameInstance()->GetSubsystem<UMT2PersistenceManager>() : nullptr;
	FMT2PersistenceBackend* Store = Manager ? Manager->GetLocalBackend() : nullptr;
	if (Store && !bUnfinishedRemoved)
	{
		// Wedding parties do not survive a restart, so neither do the engagements that needed them.
		bUnfinishedRemoved = true;
		Store->DeleteUnfinishedMarriages();
	}
	return Store;
}

bool UMT2MarriageSubsystem::IsDecidingProcess() const
{
	const UMT2ServerRuntimeSubsystem* Runtime = GetRuntime();
	const UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
	return !(Runtime && Runtime->IsMapServer()) && !(World && World->GetNetMode() == NM_Client);
}

void UMT2MarriageSubsystem::Submit(const TSharedRef<FJsonObject>& Message)
{
	if (IsDecidingProcess())
	{
		HandleRequest(ReadString(*Message, TEXT("type")), Message);
	}
	else if (UMT2ServerRuntimeSubsystem* Runtime = GetRuntime())
	{
		Runtime->SendMarriageRequest(Message);
	}
}

bool UMT2MarriageSubsystem::Push(const FString& CharacterId, const TSharedRef<FJsonObject>& Message)
{
	UMT2ServerRuntimeSubsystem* Runtime = GetRuntime();
	if (Runtime && Runtime->IsCoordinator())
	{
		return Runtime->SendMarriagePush(CharacterId, Message);
	}
	Message->SetStringField(TEXT("character_id"), CharacterId);
	HandlePush(ReadString(*Message, TEXT("type")), Message);
	return true;
}

bool UMT2MarriageSubsystem::IsOnline(const FString& CharacterId) const
{
	const UMT2ServerRuntimeSubsystem* Runtime = GetRuntime();
	return Runtime && Runtime->IsCoordinator() ? Runtime->IsCharacterOnline(CharacterId) : FindPlayer(CharacterId) != nullptr;
}

// -------------------------------------------------------------------------------------------------
// Marriages
// -------------------------------------------------------------------------------------------------

const FMT2Marriage* UMT2MarriageSubsystem::FindMarriage(const FString& CharacterId)
{
	if (CharacterId.IsEmpty())
	{
		return nullptr;
	}
	if (const TSharedPtr<FMT2Marriage>* Found = Marriages.Find(CharacterId))
	{
		return Found->Get();
	}
	if (IsDecidingProcess() && !LoadedCharacters.Contains(CharacterId))
	{
		if (FMT2PersistenceBackend* Store = GetStore())
		{
			LoadedCharacters.Add(CharacterId);
			FMT2Marriage Stored;
			if (Store->LoadMarriage(CharacterId, Stored))
			{
				AddMarriage(Stored);
				return Marriages.FindRef(CharacterId).Get();
			}
		}
	}
	return nullptr;
}

bool UMT2MarriageSubsystem::IsMarried(const AMT2PlayerState* State)
{
	const FMT2Marriage* Marriage = FindMarriage(GetCharacterId(State));
	return Marriage && Marriage->bMarried;
}

bool UMT2MarriageSubsystem::IsEngaged(const AMT2PlayerState* State)
{
	const FMT2Marriage* Marriage = FindMarriage(GetCharacterId(State));
	return Marriage && !Marriage->bMarried;
}

AMT2PlayerState* UMT2MarriageSubsystem::FindPlayer(const FString& CharacterId) const
{
	const UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
	const AGameStateBase* GameState = World ? World->GetGameState() : nullptr;
	if (!GameState || CharacterId.IsEmpty())
	{
		return nullptr;
	}
	for (APlayerState* Player : GameState->PlayerArray)
	{
		AMT2PlayerState* State = Cast<AMT2PlayerState>(Player);
		if (IsValid(State) && !State->IsInactive() && GetCharacterId(State) == CharacterId)
		{
			return State;
		}
	}
	return nullptr;
}

AMT2PlayerState* UMT2MarriageSubsystem::FindSpouse(const AMT2PlayerState* State)
{
	const FString Id = GetCharacterId(State);
	const FMT2Marriage* Marriage = FindMarriage(Id);
	return Marriage ? FindPlayer(Marriage->GetSpouseId(Id)) : nullptr;
}

void UMT2MarriageSubsystem::AddMarriage(const FMT2Marriage& Marriage)
{
	const TSharedPtr<FMT2Marriage> Shared = MakeShared<FMT2Marriage>(Marriage);
	Marriages.Add(Marriage.FirstId, Shared);
	Marriages.Add(Marriage.SecondId, Shared);
}

void UMT2MarriageSubsystem::RemoveMarriage(const FMT2Marriage& Marriage)
{
	const FMT2Marriage Removed = Marriage;
	for (const FString& Id : {Removed.FirstId, Removed.SecondId})
	{
		// A map server can hold an outdated couple beside a partner's new marriage.
		const TSharedPtr<FMT2Marriage> Current = Marriages.FindRef(Id);
		if (Current && Current->FirstId == Removed.FirstId && Current->SecondId == Removed.SecondId)
		{
			Marriages.Remove(Id);
			PendingLovePoints.Remove(Id);
		}
	}
}

void UMT2MarriageSubsystem::Save(const FMT2Marriage& Marriage)
{
	FString Error;
	if (FMT2PersistenceBackend* Store = GetStore(); Store && !Store->SaveMarriage(Marriage, Error))
	{
		// Expected for characters without a database entry (PIE): their marriage lasts for the session.
		UE_LOG(LogMT2Marriage, Warning, TEXT("The marriage of %s and %s was not saved: %s"),
			*Marriage.FirstName, *Marriage.SecondName, *Error);
	}
}

bool UMT2MarriageSubsystem::Engage(AMT2PlayerState* First, AMT2PlayerState* Second)
{
	const FString FirstId = GetCharacterId(First), SecondId = GetCharacterId(Second);
	if (FirstId.IsEmpty() || SecondId.IsEmpty() || FirstId == SecondId || FindMarriage(FirstId) || FindMarriage(SecondId))
	{
		return false;
	}
	TSharedRef<FJsonObject> Message = MakeMessage(TEXT("marriage_engage"), FirstId);
	Message->SetStringField(TEXT("name"), First->GetCharacterName());
	WriteReturnPlace(*First, *Message);
	TSharedRef<FJsonObject> Partner = MakeShared<FJsonObject>();
	Partner->SetStringField(TEXT("character_id"), SecondId);
	Partner->SetStringField(TEXT("name"), Second->GetCharacterName());
	WriteReturnPlace(*Second, *Partner);
	Message->SetObjectField(TEXT("partner"), Partner);
	Submit(Message);
	return true;
}

void UMT2MarriageSubsystem::Marry(const AMT2PlayerState* State)
{
	Submit(MakeMessage(TEXT("marriage_marry"), GetCharacterId(State)));
}

void UMT2MarriageSubsystem::Divorce(const AMT2PlayerState* State)
{
	Submit(MakeMessage(TEXT("marriage_divorce"), GetCharacterId(State)));
}

int32 UMT2MarriageSubsystem::GetBonus(const AMT2PlayerCharacter* Player, EMT2MarriageBonus Bonus)
{
	const AMT2PlayerState* State = Player ? Player->GetPlayerState<AMT2PlayerState>() : nullptr;
	const FMT2Marriage* Marriage = State ? FindMarriage(GetCharacterId(State)) : nullptr;
	if (!Marriage || !Marriage->bMarried)
	{
		return 0;
	}
	const AMT2PlayerCharacter* Spouse = GetCharacter(FindSpouse(State));
	for (const AMT2PlayerCharacter* Wearer : {Player, Spouse})
	{
		if (!Wearer)
		{
			continue;
		}
		for (const UMT2ItemUniqueTemplate* Item : Wearer->GetInventoryComponent()->GetWornUniqueItems())
		{
			if (Item->MarriageBonus != Bonus)
			{
				continue;
			}
			const bool bFeather = Spouse && (WearsLovebirdFeather(Player) || WearsLovebirdFeather(Spouse));
			const int32 Grade = MT2MarriageRules::GetGrade(MT2MarriageRules::GetLovePercent(
				*Marriage, FDateTime::UtcNow().ToUnixTimestamp(), bFeather));
			return Item->MarriageBonusByGrade.IsValidIndex(Grade) ? Item->MarriageBonusByGrade[Grade] : 0;
		}
	}
	return 0;
}

void UMT2MarriageSubsystem::AddLovePointsForExperience(const AMT2PlayerState* State, int64 Experience)
{
	const FString Id = GetCharacterId(State);
	const FMT2Marriage* Marriage = FindMarriage(Id);
	const AMT2PlayerCharacter* Player = GetCharacter(State);
	const AMT2PlayerCharacter* Spouse = Marriage && Marriage->bMarried ? GetCharacter(FindSpouse(State)) : nullptr;
	if (!Player || !Spouse)
	{
		return;
	}
	const int64 Points = MT2MarriageRules::GetLovePointsForExperience(
		Experience, State->GetCharacterLevel(), WearsLovebirdFeather(Player) || WearsLovebirdFeather(Spouse));
	if (Points > 0)
	{
		PendingLovePoints.FindOrAdd(Id) += Points;
	}
}

bool UMT2MarriageSubsystem::TeleportToSpouse(AMT2PlayerCharacter& Player)
{
	const AMT2PlayerState* State = Player.GetPlayerState<AMT2PlayerState>();
	const FString Id = GetCharacterId(State);
	if (!FindMarriage(Id))
	{
		Tell(State, TEXT("You cannot use the Wedding Ring if you are not married."));
		return false;
	}
	const UMT2ManaComponent* Mana = Player.GetManaComponent();
	if (!Mana || Mana->GetMana() < Mana->GetMaxMana() * UMT2GameplaySettings::Get().WeddingRingManaPercent / 100.0f)
	{
		Tell(State, TEXT("You do not have enough SP to use this item."));
		return false;
	}
	if (AMT2PlayerState* Spouse = FindSpouse(State))
	{
		const AMT2PlayerCharacter* Target = GetCharacter(Spouse);
		const FMT2QuestMapDefinition* Map = Target ? MT2PlayerTravel::FindCurrentMap(*Target) : nullptr;
		const UMT2DungeonSubsystem* Dungeons = Target ? Target->GetWorld()->GetSubsystem<UMT2DungeonSubsystem>() : nullptr;
		if (!Map || (Dungeons && Dungeons->GetPlayerRoom(Spouse)))
		{
			Tell(State, TEXT("You cannot go to the place where your partner is."));
			return false;
		}
		return TravelToSpouse(Player, Map->MapIndex, Map->ToGlobalPosition(FVector2D(Target->GetActorLocation())));
	}
	if (IsDecidingProcess())
	{
		Tell(State, TEXT("Your partner is not online."));
		return false;
	}
	// The answer comes back as marriage_found.
	Submit(MakeMessage(TEXT("marriage_find"), Id));
	return true;
}

bool UMT2MarriageSubsystem::TravelToSpouse(
	AMT2PlayerCharacter& Player, int32 MapIndex, const FVector2D& GlobalPosition)
{
	const UMT2GameplaySettings& Settings = UMT2GameplaySettings::Get();
	const AMT2PlayerState* State = Player.GetPlayerState<AMT2PlayerState>();
	UMT2ManaComponent* Mana = Player.GetManaComponent();
	const FMT2QuestMapDefinition* Map = FindMap(MapIndex);
	const int32* NeededLevel = Settings.TeleportScrollMapLevels.Find(MapIndex);
	const float Cost = Mana ? Mana->GetMaxMana() * Settings.WeddingRingManaPercent / 100.0f : 0.0f;
	if (!State || !Mana || Mana->GetMana() < Cost)
	{
		return false;
	}
	if (!Map || Settings.WeddingRingBlockedMaps.Contains(MapIndex) ||
		(NeededLevel && State->GetCharacterLevel() < *NeededLevel))
	{
		Tell(State, TEXT("You cannot go to the place where your partner is."));
		return false;
	}
	// A map transfer saves the character at once, so the SP is spent first and given back on failure.
	Mana->SetMana(Mana->GetMana() - Cost);
	const auto Refund = [WeakMana = TWeakObjectPtr<UMT2ManaComponent>(Mana), Cost]()
	{
		if (WeakMana.IsValid())
		{
			WeakMana->SetMana(WeakMana->GetMana() + Cost);
		}
	};
	if (!MT2PlayerTravel::TravelTo(Player, *Map, Map->ToUnrealPosition(GlobalPosition), Refund))
	{
		Refund();
		return false;
	}
	return true;
}

// -------------------------------------------------------------------------------------------------
// Wedding parties
// -------------------------------------------------------------------------------------------------

FMT2Wedding* UMT2MarriageSubsystem::FindWedding(const FString& CoupleId)
{
	return Weddings.FindByPredicate([&](const FMT2Wedding& Wedding) { return Wedding.IsCouple(CoupleId); });
}

const FMT2Wedding* UMT2MarriageSubsystem::FindAttendedWedding(const FString& CharacterId) const
{
	// The own wedding first, then the party joined last.
	const FMT2Wedding* Attended = nullptr;
	for (const FMT2Wedding& Wedding : Weddings)
	{
		if (Wedding.IsCouple(CharacterId))
		{
			return &Wedding;
		}
		if (Wedding.IsGuest(CharacterId))
		{
			Attended = &Wedding;
		}
	}
	return Attended;
}

bool UMT2MarriageSubsystem::IsOnWeddingMap(const AMT2PlayerState* State) const
{
	const AMT2PlayerCharacter* Character = GetCharacter(State);
	const FMT2QuestMapDefinition* Map = Character ? MT2PlayerTravel::FindCurrentMap(*Character) : nullptr;
	return Map && Map->MapIndex == UMT2GameplaySettings::Get().WeddingMapIndex;
}

bool UMT2MarriageSubsystem::IsAtOwnWedding(const AMT2PlayerState* State)
{
	const FString Id = GetCharacterId(State);
	return !Id.IsEmpty() && FindWedding(Id) && IsOnWeddingMap(State);
}

void UMT2MarriageSubsystem::JoinWedding(const AMT2PlayerState* State, const FString& CoupleId)
{
	const FString Id = GetCharacterId(State);
	if (Id.IsEmpty() || !FindWedding(CoupleId))
	{
		Tell(State, TEXT("This wedding is already over."));
		return;
	}
	TSharedRef<FJsonObject> Message = MakeMessage(TEXT("marriage_join"), Id);
	Message->SetStringField(TEXT("couple_id"), CoupleId);
	WriteReturnPlace(*State, *Message);
	Submit(Message);
}

void UMT2MarriageSubsystem::EndWedding(const AMT2PlayerState* State)
{
	Submit(MakeMessage(TEXT("marriage_end_wedding"), GetCharacterId(State)));
}

void UMT2MarriageSubsystem::SetWeddingMusic(const AMT2PlayerState* State, bool bEnabled)
{
	if (IsAtOwnWedding(State))
	{
		Parties.FindOrAdd(FindWedding(GetCharacterId(State))->FirstId).bMusic = bEnabled;
		RefreshPlayers();
	}
}

void UMT2MarriageSubsystem::SetWeddingNight(const AMT2PlayerState* State, bool bEnabled)
{
	if (IsAtOwnWedding(State))
	{
		Parties.FindOrAdd(FindWedding(GetCharacterId(State))->FirstId).bNight = bEnabled;
		RefreshPlayers();
	}
}

bool UMT2MarriageSubsystem::IsWeddingMusicPlaying(const AMT2PlayerState* State) const
{
	const FString Id = GetCharacterId(State);
	const FMT2Wedding* Wedding = Weddings.FindByPredicate(
		[&](const FMT2Wedding& Entry) { return Entry.IsCouple(Id); });
	const FParty* Party = Wedding ? Parties.Find(Wedding->FirstId) : nullptr;
	return Party && Party->bMusic;
}

void UMT2MarriageSubsystem::CloseWedding(int32 Index)
{
	const FString FirstId = Weddings[Index].FirstId, SecondId = Weddings[Index].SecondId;
	TArray<FMT2Wedding> Remaining = Weddings;
	Remaining.RemoveAt(Index);
	SetWeddings(MoveTemp(Remaining));
	PushWeddings();
	if (const FMT2Marriage* Marriage = FindMarriage(FirstId); Marriage && !Marriage->bMarried)
	{
		// No ceremony took place: the engagement ends with the party.
		if (FMT2PersistenceBackend* Store = GetStore())
		{
			Store->DeleteMarriage(FirstId);
		}
		RemoveMarriage(*Marriage);
		PushState(FirstId);
		PushState(SecondId);
	}
}

void UMT2MarriageSubsystem::UpdateWeddings(int64 Now)
{
	if (!IsDecidingProcess())
	{
		return;
	}
	for (int32 Index = Weddings.Num() - 1; Index >= 0; --Index)
	{
		if (Weddings[Index].EndsAt <= Now)
		{
			CloseWedding(Index);
		}
	}
}

void UMT2MarriageSubsystem::SetWeddings(TArray<FMT2Wedding> NewWeddings)
{
	const TArray<FMT2Wedding> Previous = MoveTemp(Weddings);
	Weddings = MoveTemp(NewWeddings);
	bWeddingsKnown = true;
	for (const FMT2Wedding& Wedding : Previous)
	{
		if (!FindWedding(Wedding.FirstId))
		{
			Parties.Remove(Wedding.FirstId);
			BeginLeaving(Wedding);
		}
	}
}

void UMT2MarriageSubsystem::EnterWedding(AMT2PlayerState* State)
{
	const UMT2GameplaySettings& Settings = UMT2GameplaySettings::Get();
	AMT2PlayerCharacter* Character = GetCharacter(State);
	const FMT2QuestMapDefinition* Map = FindMap(Settings.WeddingMapIndex);
	if (!Character || !Map ||
		!MT2PlayerTravel::TravelTo(*Character, *Map, Map->ToUnrealPosition(Map->GlobalOrigin + Settings.WeddingEntrance)))
	{
		UE_LOG(LogMT2Marriage, Warning, TEXT("%s could not enter the wedding map."), *GetNameSafe(State));
		Tell(State, TEXT("The wedding map cannot be reached right now. Please try again from the Old Lady."));
	}
}

void UMT2MarriageSubsystem::BeginLeaving(const FMT2Wedding& Wedding)
{
	const UMT2GameplaySettings& Settings = UMT2GameplaySettings::Get();
	for (const FMT2WeddingGuest& Guest : Wedding.Guests)
	{
		AMT2PlayerState* State = FindPlayer(Guest.CharacterId);
		if (!State || !IsOnWeddingMap(State) || FindAttendedWedding(Guest.CharacterId))
		{
			continue;
		}
		Tell(State, TEXT("The wedding is over."));
		Tell(State, TEXT("You will leave automatically."));
		LeavingGuests.Add(Guest.CharacterId, Guest);
		if (!Wedding.IsCouple(Guest.CharacterId) && State->GetCharacterLevel() >= Settings.WeddingGiftLevel)
		{
			GetCharacter(State)->GetInventoryComponent()->AddItemByVnumPartial(
				Settings.WeddingGiftVnum, Settings.WeddingGiftCount);
		}
	}
	if (!LeavingGuests.IsEmpty())
	{
		GetGameInstance()->GetTimerManager().SetTimer(
			LeaveTimer, this, &UMT2MarriageSubsystem::SendGuestsHome, TickSeconds, false);
	}
}

void UMT2MarriageSubsystem::SendGuestsHome()
{
	const TMap<FString, FMT2WeddingGuest> Leaving = MoveTemp(LeavingGuests);
	LeavingGuests.Reset();
	for (const TPair<FString, FMT2WeddingGuest>& Guest : Leaving)
	{
		if (AMT2PlayerState* State = FindPlayer(Guest.Key); State && IsOnWeddingMap(State))
		{
			SendHome(*State, &Guest.Value);
		}
	}
}

void UMT2MarriageSubsystem::SendHome(AMT2PlayerState& State, const FMT2WeddingGuest* Guest)
{
	AMT2PlayerCharacter* Character = GetCharacter(&State);
	const FMT2QuestMapDefinition* Map = Guest ? FindMap(Guest->ReturnMapIndex) : nullptr;
	if (!Character || (Map && MT2PlayerTravel::TravelTo(*Character, *Map, Map->ToUnrealPosition(Guest->ReturnPosition))))
	{
		return;
	}
	// Unknown or unreachable: the first village of the player's empire.
	UMT2QuestNode_Warp* Village = NewObject<UMT2QuestNode_Warp>();
	Village->bToEmpireVillage = true;
	FMT2QuestContext Context;
	Context.Player = Character;
	Context.PlayerState = &State;
	Village->Execute(Context);
}

// -------------------------------------------------------------------------------------------------
// Refresh
// -------------------------------------------------------------------------------------------------

void UMT2MarriageSubsystem::Tick()
{
	UpdateWeddings(FDateTime::UtcNow().ToUnixTimestamp());
	RefreshPlayers();
}

void UMT2MarriageSubsystem::RefreshPlayers()
{
	const UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
	const AGameStateBase* GameState = World && World->GetNetMode() != NM_Client ? World->GetGameState() : nullptr;
	if (!GameState)
	{
		return;
	}
	const TMap<FString, int64> Points = MoveTemp(PendingLovePoints);
	PendingLovePoints.Reset();
	for (const TPair<FString, int64>& Entry : Points)
	{
		TSharedRef<FJsonObject> Message = MakeMessage(TEXT("marriage_points"), Entry.Key);
		Message->SetNumberField(TEXT("points"), static_cast<double>(Entry.Value));
		Submit(Message);
	}

	const int64 Now = FDateTime::UtcNow().ToUnixTimestamp();
	// PlayerArray can change while players travel.
	const TArray<APlayerState*> Players = ObjectPtrDecay(GameState->PlayerArray);
	for (APlayerState* Player : Players)
	{
		AMT2PlayerState* State = Cast<AMT2PlayerState>(Player);
		const FString Id = GetCharacterId(State);
		if (Id.IsEmpty() || !State->GetMarriageComponent())
		{
			continue;
		}
		FMT2MarriageSnapshot Snapshot;
		if (const FMT2Marriage* Marriage = FindMarriage(Id))
		{
			const AMT2PlayerState* Spouse = FindSpouse(State);
			const AMT2PlayerCharacter* SpouseCharacter = GetCharacter(Spouse);
			Snapshot.SpouseId = Marriage->GetSpouseId(Id);
			Snapshot.SpouseName = Marriage->GetSpouseName(Id);
			Snapshot.bMarried = Marriage->bMarried;
			Snapshot.bSpouseOnline = Spouse || OnlineElsewhere.Contains(Snapshot.SpouseId);
			Snapshot.bSpouseNear = Marriage->bMarried && SpouseCharacter && GetCharacter(State);
			Snapshot.LovePercent = MT2MarriageRules::GetLovePercent(*Marriage, Now, SpouseCharacter &&
				(WearsLovebirdFeather(GetCharacter(State)) || WearsLovebirdFeather(SpouseCharacter)));
		}
		const bool bOnWeddingMap = IsOnWeddingMap(State);
		const FMT2Wedding* Wedding = bOnWeddingMap ? FindAttendedWedding(Id) : nullptr;
		if (const FParty* Party = Wedding ? Parties.Find(Wedding->FirstId) : nullptr)
		{
			Snapshot.bWeddingMusic = Party->bMusic;
			Snapshot.bWeddingNight = Party->bNight;
		}
		State->GetMarriageComponent()->SetSnapshot(Snapshot);

		// Someone who logs in on the wedding map after the party has no other way out. In the editor
		// the map can be opened directly, so there only the guests of a finished party leave.
		if (bOnWeddingMap && !Wedding && World->WorldType == EWorldType::Game && !State->IsAdmin() &&
			(bWeddingsKnown || IsDecidingProcess()) && !LeavingGuests.Contains(Id))
		{
			SendHome(*State, nullptr);
		}
	}
}

// -------------------------------------------------------------------------------------------------
// Messages
// -------------------------------------------------------------------------------------------------

void UMT2MarriageSubsystem::PushState(const FString& CharacterId)
{
	TSharedRef<FJsonObject> Message = MakeMessage(TEXT("marriage_state"));
	if (const FMT2Marriage* Marriage = FindMarriage(CharacterId))
	{
		TSharedRef<FJsonObject> Value = MakeShared<FJsonObject>();
		MT2MarriageRules::Write(*Marriage, *Value);
		Message->SetObjectField(TEXT("marriage"), Value);
		Message->SetBoolField(TEXT("spouse_online"), IsOnline(Marriage->GetSpouseId(CharacterId)));
	}
	Push(CharacterId, Message);
}

TSharedRef<FJsonObject> UMT2MarriageSubsystem::MakeWeddingList() const
{
	TSharedRef<FJsonObject> Message = MakeMessage(TEXT("marriage_weddings"));
	TArray<TSharedPtr<FJsonValue>> Values;
	for (const FMT2Wedding& Wedding : Weddings)
	{
		TSharedRef<FJsonObject> Value = MakeShared<FJsonObject>();
		MT2MarriageRules::Write(Wedding, *Value);
		Values.Add(MakeShared<FJsonValueObject>(Value));
	}
	Message->SetArrayField(TEXT("weddings"), Values);
	return Message;
}

void UMT2MarriageSubsystem::PushWeddings()
{
	if (UMT2ServerRuntimeSubsystem* Runtime = GetRuntime(); Runtime && Runtime->IsCoordinator())
	{
		Runtime->BroadcastToMapServers(MakeWeddingList());
	}
}

void UMT2MarriageSubsystem::HandleCharacterPresence(const FString& CharacterId, bool bOnline)
{
	if (bOnline)
	{
		PushState(CharacterId);
	}
	if (const FMT2Marriage* Marriage = FindMarriage(CharacterId))
	{
		PushState(Marriage->GetSpouseId(CharacterId));
	}
}

void UMT2MarriageSubsystem::HandleRequest(const FString& Type, const TSharedRef<FJsonObject>& Message)
{
	const FString CharacterId = ReadString(*Message, TEXT("character_id"));
	if (!IsDecidingProcess() || CharacterId.IsEmpty())
	{
		return;
	}
	const int64 Now = FDateTime::UtcNow().ToUnixTimestamp();

	if (Type == TEXT("marriage_engage"))
	{
		const TSharedPtr<FJsonObject>* Partner = nullptr;
		if (!Message->TryGetObjectField(TEXT("partner"), Partner))
		{
			return;
		}
		FMT2Marriage Marriage;
		Marriage.FirstId = CharacterId;
		Marriage.SecondId = ReadString(**Partner, TEXT("character_id"));
		Marriage.FirstName = ReadString(*Message, TEXT("name"));
		Marriage.SecondName = ReadString(**Partner, TEXT("name"));
		Marriage.EngagedAt = Now;
		if (!Marriage.IsValid() || Marriage.FirstId == Marriage.SecondId ||
			FindMarriage(Marriage.FirstId) || FindMarriage(Marriage.SecondId))
		{
			UE_LOG(LogMT2Marriage, Warning, TEXT("Rejected the engagement of %s and %s."),
				*Marriage.FirstName, *Marriage.SecondName);
			return;
		}
		AddMarriage(Marriage);
		Save(Marriage);
		FMT2Wedding Wedding;
		Wedding.FirstId = Marriage.FirstId;
		Wedding.SecondId = Marriage.SecondId;
		Wedding.FirstName = Marriage.FirstName;
		Wedding.SecondName = Marriage.SecondName;
		Wedding.EndsAt = Now + UMT2GameplaySettings::Get().WeddingDurationMinutes * 60;
		AddGuest(Wedding, Wedding.FirstId, *Message);
		AddGuest(Wedding, Wedding.SecondId, **Partner);
		Weddings.Add(Wedding);
		PushState(Marriage.FirstId);
		PushState(Marriage.SecondId);
		PushWeddings();
		Push(Marriage.FirstId, MakeMessage(TEXT("marriage_enter")));
		Push(Marriage.SecondId, MakeMessage(TEXT("marriage_enter")));
		return;
	}
	if (Type == TEXT("marriage_join"))
	{
		if (FMT2Wedding* Wedding = FindWedding(ReadString(*Message, TEXT("couple_id"))))
		{
			// A guest attends one party at a time.
			for (FMT2Wedding& Other : Weddings)
			{
				if (&Other != Wedding && !Other.IsCouple(CharacterId))
				{
					Other.Guests.RemoveAll([&](const FMT2WeddingGuest& Guest) { return Guest.CharacterId == CharacterId; });
				}
			}
			AddGuest(*Wedding, CharacterId, *Message);
			PushWeddings();
			Push(CharacterId, MakeMessage(TEXT("marriage_enter")));
		}
		return;
	}
	if (Type == TEXT("marriage_position"))
	{
		// The spouse's server answers a marriage_find; pass it on to the ring's owner.
		TSharedRef<FJsonObject> Answer = MakeShared<FJsonObject>(*Message);
		Answer->SetStringField(TEXT("type"), TEXT("marriage_found"));
		Push(ReadString(*Message, TEXT("requester_id")), Answer);
		return;
	}

	const FMT2Marriage* Found = FindMarriage(CharacterId);
	if (!Found)
	{
		return;
	}
	FMT2Marriage Marriage = *Found;
	if (Type == TEXT("marriage_find"))
	{
		TSharedRef<FJsonObject> Question = MakeMessage(TEXT("marriage_locate"));
		Question->SetStringField(TEXT("requester_id"), CharacterId);
		if (!IsOnline(Marriage.GetSpouseId(CharacterId)) || !Push(Marriage.GetSpouseId(CharacterId), Question))
		{
			Push(CharacterId, MakeMessage(TEXT("marriage_found")));
		}
	}
	else if (Type == TEXT("marriage_end_wedding"))
	{
		const int32 Index = Weddings.IndexOfByPredicate(
			[&](const FMT2Wedding& Wedding) { return Wedding.IsCouple(CharacterId); });
		if (Index != INDEX_NONE)
		{
			CloseWedding(Index);
		}
	}
	else if (Type == TEXT("marriage_divorce"))
	{
		if (FMT2PersistenceBackend* Store = GetStore())
		{
			Store->DeleteMarriage(CharacterId);
		}
		RemoveMarriage(Marriage);
		const int32 Index = Weddings.IndexOfByPredicate(
			[&](const FMT2Wedding& Wedding) { return Wedding.IsCouple(CharacterId); });
		if (Index != INDEX_NONE)
		{
			CloseWedding(Index);
		}
		PushState(Marriage.FirstId);
		PushState(Marriage.SecondId);
	}
	else if (Type == TEXT("marriage_marry") || Type == TEXT("marriage_points"))
	{
		int64 Points = 0;
		if (Message->TryGetNumberField(TEXT("points"), Points) && Points > 0 && Marriage.bMarried)
		{
			Marriage.LovePoints = FMath::Min(Marriage.LovePoints + Points, MT2MarriageRules::MaximumLovePoints);
		}
		Marriage.bMarried |= Type == TEXT("marriage_marry");
		AddMarriage(Marriage);
		Save(Marriage);
		PushState(Marriage.FirstId);
		PushState(Marriage.SecondId);
	}
}

void UMT2MarriageSubsystem::HandlePush(const FString& Type, const TSharedRef<FJsonObject>& Message)
{
	const FString CharacterId = ReadString(*Message, TEXT("character_id"));
	if (Type == TEXT("marriage_weddings"))
	{
		TArray<FMT2Wedding> Received;
		const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
		if (Message->TryGetArrayField(TEXT("weddings"), Values))
		{
			for (const TSharedPtr<FJsonValue>& Value : *Values)
			{
				const TSharedPtr<FJsonObject>* Entry = nullptr;
				if (Value.IsValid() && Value->TryGetObject(Entry))
				{
					Received.Add(MT2MarriageRules::ReadWedding(**Entry));
				}
			}
		}
		SetWeddings(MoveTemp(Received));
		RefreshPlayers();
		return;
	}
	if (Type == TEXT("marriage_state"))
	{
		if (!IsDecidingProcess())
		{
			const TSharedPtr<FJsonObject>* Value = nullptr;
			if (Message->TryGetObjectField(TEXT("marriage"), Value))
			{
				const FMT2Marriage Marriage = MT2MarriageRules::ReadMarriage(**Value);
				AddMarriage(Marriage);
				bool bOnline = false;
				Message->TryGetBoolField(TEXT("spouse_online"), bOnline);
				const FString& SpouseId = Marriage.GetSpouseId(CharacterId);
				bOnline ? (void)OnlineElsewhere.Add(SpouseId) : (void)OnlineElsewhere.Remove(SpouseId);
			}
			else if (const TSharedPtr<FMT2Marriage> Old = Marriages.FindRef(CharacterId))
			{
				RemoveMarriage(*Old);
			}
		}
		RefreshPlayers();
		return;
	}

	AMT2PlayerState* State = FindPlayer(CharacterId);
	AMT2PlayerCharacter* Character = GetCharacter(State);
	if (Type == TEXT("marriage_enter"))
	{
		if (State)
		{
			EnterWedding(State);
		}
		return;
	}
	if (Type == TEXT("marriage_locate"))
	{
		TSharedRef<FJsonObject> Answer = MakeMessage(TEXT("marriage_position"), CharacterId);
		Answer->SetStringField(TEXT("requester_id"), ReadString(*Message, TEXT("requester_id")));
		const FMT2QuestMapDefinition* Map = Character ? MT2PlayerTravel::FindCurrentMap(*Character) : nullptr;
		const UMT2DungeonSubsystem* Dungeons = Character
			? Character->GetWorld()->GetSubsystem<UMT2DungeonSubsystem>() : nullptr;
		const AMT2GameStateBase* GameState = Character ? Character->GetWorld()->GetGameState<AMT2GameStateBase>() : nullptr;
		if (Map)
		{
			const FVector2D Position = Map->ToGlobalPosition(FVector2D(Character->GetActorLocation()));
			// Dungeon rooms are the original's private maps: nobody can be brought into one.
			Answer->SetNumberField(TEXT("map_index"), Dungeons && Dungeons->GetPlayerRoom(State) ? 0 : Map->MapIndex);
			Answer->SetNumberField(TEXT("channel"), GameState ? GameState->GetServerChannel() : 0);
			Answer->SetNumberField(TEXT("x"), Position.X);
			Answer->SetNumberField(TEXT("y"), Position.Y);
		}
		Submit(Answer);
		return;
	}
	if (Type == TEXT("marriage_found") && Character)
	{
		int32 MapIndex = 0, Channel = 0;
		FVector2D Position = FVector2D::ZeroVector;
		Message->TryGetNumberField(TEXT("channel"), Channel);
		Message->TryGetNumberField(TEXT("x"), Position.X);
		Message->TryGetNumberField(TEXT("y"), Position.Y);
		if (!Message->TryGetNumberField(TEXT("map_index"), MapIndex))
		{
			Tell(State, TEXT("Your partner is not online."));
			return;
		}
		const AMT2GameStateBase* GameState = Character->GetWorld()->GetGameState<AMT2GameStateBase>();
		if (const int32 OwnChannel = GameState ? GameState->GetServerChannel() : 0; Channel != OwnChannel)
		{
			Tell(State, *FString::Printf(TEXT("Your partner is on channel %d. (You are on channel %d.)"), Channel, OwnChannel));
			return;
		}
		TravelToSpouse(*Character, MapIndex, Position);
	}
}
