/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "Items/Templates/MT2ItemUseTalismanTemplate.h"

#include "Characters/MT2PlayerCharacter.h"
#include "Components/MT2HealthComponent.h"
#include "Config/MT2GameplaySettings.h"
#include "Dungeons/MT2DungeonSubsystem.h"
#include "EngineUtils.h"
#include "Items/MT2InventoryComponent.h"
#include "Items/MT2ItemUtils.h"
#include "Player/MT2PlayerController.h"
#include "Player/MT2PlayerState.h"
#include "Quests/MT2QuestTableAsset.h"
#include "Storage/MT2StorageComponent.h"
#include "World/MT2MapPresentationActor.h"
#include "World/MT2PlayerTravel.h"

namespace
{
	bool Refuse(const AMT2PlayerCharacter& Character, const TCHAR* Message)
	{
		if (auto* Controller = Cast<AMT2PlayerController>(Character.GetController()))
		{
			Controller->SendSystemChatMessage(Message);
		}
		return false;
	}

	// Legacy map indices: 1-19 Shinsoo, 20-39 Chunjo, 40-59 Jinno, the others belong to nobody.
	bool BelongsToAnotherEmpire(int32 MapIndex, EMT2Empire Empire)
	{
		const EMT2Empire Owner = MapIndex < 20 ? EMT2Empire::Shinsoo : MapIndex < 40 ? EMT2Empire::Chunjo
			: MapIndex < 60 ? EMT2Empire::Jinno : EMT2Empire::None;
		return Owner != EMT2Empire::None && Owner != Empire;
	}
}

const FMT2QuestMapDefinition* UMT2ItemUseTalismanTemplate::FindRememberedMap(
	const FMT2ItemInstanceData& Item, FVector2D& OutPosition)
{
	const FVector2D Global(MT2ItemUtils::GetNumericSocket(Item, 0), MT2ItemUtils::GetNumericSocket(Item, 1));
	const UMT2QuestTableAsset* Tables = Global.X == 0.0 ? nullptr
		: LoadObject<UMT2QuestTableAsset>(nullptr, UMT2QuestTableAsset::GetAssetPath());
	const FMT2QuestMapDefinition* Map = Tables ? Tables->FindMapAtGlobalPosition(Global) : nullptr;
	if (Map)
	{
		OutPosition = Map->ToUnrealPosition(Global);
	}
	return Map;
}

EMT2ItemUseExecution UMT2ItemUseTalismanTemplate::ExecuteUse(
	AMT2PlayerCharacter& Character, UMT2InventoryComponent& Inventory, int32 InventorySlot) const
{
	const AMT2PlayerState* State = Character.GetPlayerState<AMT2PlayerState>();
	UMT2HealthComponent* Health = Character.GetHealthComponent();
	if (Kind == EMT2TeleportScrollKind::None || !State || !Health || Character.IsStunned())
	{
		return EMT2ItemUseExecution::Rejected;
	}
	const FMT2QuestMapDefinition* CurrentMap = MT2PlayerTravel::FindCurrentMap(Character);
	if (!CurrentMap || UMT2GameplaySettings::Get().TeleportScrollBlockedMaps.Contains(CurrentMap->MapIndex))
	{
		Refuse(Character, TEXT("You cannot use this item here."));
		return EMT2ItemUseExecution::Rejected;
	}
	if (const auto* Controller = Cast<AMT2PlayerController>(Character.GetController());
		Controller && Controller->IsMapTransferPending())
	{
		return EMT2ItemUseExecution::Rejected;
	}
	if (Character.GetStorageComponent()->RefuseTravel()) { return EMT2ItemUseExecution::Rejected; }
	const float NeededHealth = Health->GetMaxHealth() * HealthCostPercent / 100.0f;
	if (Health->GetHealth() < NeededHealth)
	{
		Refuse(Character, TEXT("You do not have enough HP to use this item."));
		return EMT2ItemUseExecution::Rejected;
	}
	const float HealthCost = FMath::Clamp(
		Health->GetHealth() - Health->GetMaxHealth() * MinimumHealthPercent / 100.0f, 0.0f, NeededHealth);

	if (MT2ItemUtils::GetNumericSocket(Inventory.GetSlots()[InventorySlot], 0) != 0)
	{
		// As in the original, the way back with a town scroll costs no health.
		return ReturnToPosition(Character, Inventory, InventorySlot, *CurrentMap,
			Kind == EMT2TeleportScrollKind::Town ? 0.0f : HealthCost);
	}

	const UMT2DungeonSubsystem* Dungeons = Character.GetWorld()->GetSubsystem<UMT2DungeonSubsystem>();
	const bool bInDungeon = Dungeons && Dungeons->GetPlayerRoom(State);
	if (Kind == EMT2TeleportScrollKind::Location)
	{
		if (bInDungeon)
		{
			Refuse(Character, TEXT("You cannot use this item inside a dungeon."));
			return EMT2ItemUseExecution::Rejected;
		}
		return RememberPosition(Character, Inventory, InventorySlot, *CurrentMap)
			? EMT2ItemUseExecution::Accepted : EMT2ItemUseExecution::Rejected;
	}

	const TActorIterator<AMT2MapPresentationActor> Presentation(Character.GetWorld());
	if (!Presentation)
	{
		return EMT2ItemUseExecution::Rejected;
	}
	const FVector2D Town = Presentation->GetTownSpawn(State->GetEmpire());
	if (FVector2D::Distance(Town, FVector2D(Character.GetActorLocation())) < MinimumDistance)
	{
		Refuse(Character, TEXT("You are too close to the destination."));
		return EMT2ItemUseExecution::Rejected;
	}
	// A dungeon cannot be entered again this way, so there the scroll is neither marked nor used up.
	if (!bInDungeon && !RememberPosition(Character, Inventory, InventorySlot, *CurrentMap))
	{
		return EMT2ItemUseExecution::Rejected;
	}
	if (!MT2PlayerTravel::TeleportOnCurrentMap(Character, Town))
	{
		return EMT2ItemUseExecution::Rejected;
	}
	Health->SetHealth(Health->GetHealth() - HealthCost);
	return EMT2ItemUseExecution::Accepted;
}

bool UMT2ItemUseTalismanTemplate::RememberPosition(AMT2PlayerCharacter& Character,
	UMT2InventoryComponent& Inventory, int32 InventorySlot, const FMT2QuestMapDefinition& Map) const
{
	const AMT2PlayerState* State = Character.GetPlayerState<AMT2PlayerState>();
	const FVector2D Global = Map.ToGlobalPosition(FVector2D(Character.GetActorLocation()));
	if (BelongsToAnotherEmpire(Map.MapIndex, State->GetEmpire()) || !Map.ContainsGlobalPosition(Global))
	{
		return Refuse(Character, TEXT("This position cannot be remembered."));
	}
	const int32 X = FMath::RoundToInt32(Global.X), Y = FMath::RoundToInt32(Global.Y);
	if (Inventory.GetSlots()[InventorySlot].Count == 1)
	{
		return Inventory.SetItemSocketValue(InventorySlot, 0, X) && Inventory.SetItemSocketValue(InventorySlot, 1, Y);
	}
	// Only one scroll of the stack remembers the position, in a slot of its own.
	FMT2ItemSlot Marked = Inventory.GetSlots()[InventorySlot];
	Marked.Count = 1;
	MT2ItemUtils::NormalizeNumericSockets(Marked, this);
	MT2ItemUtils::SetNumericSocket(Marked, 0, X);
	MT2ItemUtils::SetNumericSocket(Marked, 1, Y);
	if (Inventory.AddItemSlotPartial(Marked) != 1)
	{
		return Refuse(Character, TEXT("There is not enough space in your inventory."));
	}
	return Inventory.ConsumeItemAtSlot(InventorySlot);
}

EMT2ItemUseExecution UMT2ItemUseTalismanTemplate::ReturnToPosition(AMT2PlayerCharacter& Character,
	UMT2InventoryComponent& Inventory, int32 InventorySlot, const FMT2QuestMapDefinition& CurrentMap, float HealthCost) const
{
	const AMT2PlayerState* State = Character.GetPlayerState<AMT2PlayerState>();
	UMT2HealthComponent* Health = Character.GetHealthComponent();
	FMT2ItemSlot Scroll = Inventory.GetSlots()[InventorySlot];
	Scroll.Count = 1;
	FVector2D Position;
	const FMT2QuestMapDefinition* Map = FindRememberedMap(Scroll, Position);
	if (!Map)
	{
		Refuse(Character, TEXT("The remembered position no longer exists."));
		return EMT2ItemUseExecution::Rejected;
	}
	if (const int32* Level = UMT2GameplaySettings::Get().TeleportScrollMapLevels.Find(Map->MapIndex);
		Level && State->GetCharacterLevel() < *Level)
	{
		Refuse(Character, TEXT("Your level is too low to go there."));
		return EMT2ItemUseExecution::Rejected;
	}
	if (BelongsToAnotherEmpire(Map->MapIndex, State->GetEmpire()))
	{
		Refuse(Character, TEXT("The remembered position belongs to another empire."));
		Inventory.SetItemSocketValue(InventorySlot, 0, 0);
		Inventory.SetItemSocketValue(InventorySlot, 1, 0);
		return EMT2ItemUseExecution::Rejected;
	}

	if (Map->MapIndex == CurrentMap.MapIndex)
	{
		if (FVector2D::Distance(Position, FVector2D(Character.GetActorLocation())) < MinimumDistance)
		{
			Refuse(Character, TEXT("You are too close to the destination."));
			return EMT2ItemUseExecution::Rejected;
		}
		if (!MT2PlayerTravel::TeleportOnCurrentMap(Character, Position))
		{
			return EMT2ItemUseExecution::Rejected;
		}
		Health->SetHealth(Health->GetHealth() - HealthCost);
		return EMT2ItemUseExecution::Consume;
	}

	// The transfer saves the character at once, so the scroll and the health are spent before it starts.
	Inventory.ConsumeItemAtSlot(InventorySlot);
	Health->SetHealth(Health->GetHealth() - HealthCost);
	const auto Refund = [WeakInventory = TWeakObjectPtr<UMT2InventoryComponent>(&Inventory),
		WeakHealth = TWeakObjectPtr<UMT2HealthComponent>(Health), Scroll, HealthCost]()
	{
		if (WeakInventory.IsValid())
		{
			WeakInventory->AddItemSlotPartial(Scroll);
		}
		if (WeakHealth.IsValid() && !WeakHealth->IsDead())
		{
			WeakHealth->SetHealth(WeakHealth->GetHealth() + HealthCost);
		}
	};
	if (!MT2PlayerTravel::TravelTo(Character, *Map, Position, Refund))
	{
		Refund();
		return EMT2ItemUseExecution::Rejected;
	}
	return EMT2ItemUseExecution::Accepted;
}
