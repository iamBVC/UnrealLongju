/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "Items/MT2InventoryComponent.h"

#include "Characters/MT2PlayerCharacter.h"
#include "Components/MT2HealthComponent.h"
#include "Config/MT2GameplaySettings.h"
#include "Items/MT2ItemUtils.h"
#include "Items/MT2WorldItem.h"
#include "Items/Templates/MT2ItemMetinSocketActionTemplate.h"
#include "Items/Templates/MT2ItemMetinStoneTemplate.h"
#include "Items/Types/MT2ItemActionResults.h"
#include "Player/MT2PlayerState.h"
#include "Trade/MT2TradeComponent.h"

namespace
{
	const UMT2ItemMetinStoneTemplate* ResolveBrokenStone()
	{
		const UClass* StoneClass = UMT2GameplaySettings::Get().BrokenMetinStoneTemplate.LoadSynchronous();
		return StoneClass ? Cast<UMT2ItemMetinStoneTemplate>(StoneClass->GetDefaultObject()) : nullptr;
	}
}

bool UMT2InventoryComponent::CanApplySocketItem(int32 SourceSlot, int32 TargetSlot, bool bTargetEquipped,
	const FMT2ItemSlot& ExpectedSource, const FMT2ItemSlot& ExpectedTarget) const
{
	const AMT2PlayerCharacter* Character = Cast<AMT2PlayerCharacter>(GetOwner());
	const UMT2HealthComponent* Health = Character ? Character->GetHealthComponent() : nullptr;
	const AMT2PlayerState* PlayerState = Character ? Character->GetPlayerState<AMT2PlayerState>() : nullptr;
	if (!Character || !Character->HasAuthority() || !Health || Health->IsDead() || !PlayerState ||
		(PlayerState->GetTradeComponent() && PlayerState->GetTradeComponent()->IsTrading()))
	{
		return false;
	}
	const auto Matches = [](const TArray<FMT2ItemSlot>& Items, int32 Index, const FMT2ItemSlot& Expected)
	{
		return Items.IsValidIndex(Index) && !Items[Index].IsEmpty() && Items[Index].Count == Expected.Count &&
			MT2ItemUtils::HaveSameInstanceData(Items[Index], Expected);
	};
	return (bTargetEquipped || SourceSlot != TargetSlot) && Matches(Slots, SourceSlot, ExpectedSource) &&
		Matches(bTargetEquipped ? Equipment : Slots, TargetSlot, ExpectedTarget);
}

void UMT2InventoryComponent::CommitSocketItem(
	int32 SourceSlot, int32 TargetSlot, bool bTargetEquipped, FMT2ItemSlot&& StagedTarget)
{
	(bTargetEquipped ? Equipment : Slots)[TargetSlot] = MoveTemp(StagedTarget);
	if (--Slots[SourceSlot].Count <= 0)
	{
		Slots[SourceSlot] = FMT2ItemSlot();
	}
	OnInventoryChanged.Broadcast();
	if (bTargetEquipped)
	{
		OnEquipmentChanged.Broadcast();
	}
	GetOwner()->ForceNetUpdate();
}

EMT2MetinSocketApplyResult UMT2InventoryComponent::ApplyMetinStone(int32 SourceSlot, int32 TargetSlot,
	bool bTargetEquipped, const FMT2ItemSlot& ExpectedSource, const FMT2ItemSlot& ExpectedTarget)
{
	if (!CanApplySocketItem(SourceSlot, TargetSlot, bTargetEquipped, ExpectedSource, ExpectedTarget))
	{
		return EMT2MetinSocketApplyResult::Invalid;
	}
	const UMT2ItemMetinStoneTemplate* BrokenStone = ResolveBrokenStone();
	if (!BrokenStone)
	{
		UE_LOG(LogTemp, Error, TEXT("BrokenMetinStoneTemplate is not configured; Metin stone was not used."));
		return EMT2MetinSocketApplyResult::Invalid;
	}
	FMT2ItemSlot StagedTarget = (bTargetEquipped ? Equipment : Slots)[TargetSlot];
	const UMT2ItemMetinStoneTemplate* Stone =
		Cast<UMT2ItemMetinStoneTemplate>(ResolveTemplate(Slots[SourceSlot].Vnum));
	const UMT2ItemTemplate* TargetTemplate = ResolveTemplate(StagedTarget.Vnum);
	if (!Stone || !TargetTemplate)
	{
		return EMT2MetinSocketApplyResult::Incompatible;
	}

	const EMT2MetinSocketApplyResult Result =
		Stone->AttachToEquipment(StagedTarget, *TargetTemplate, *BrokenStone);
	if (Result == EMT2MetinSocketApplyResult::Success || Result == EMT2MetinSocketApplyResult::Failed)
	{
		CommitSocketItem(SourceSlot, TargetSlot, bTargetEquipped, MoveTemp(StagedTarget));
	}
	return Result;
}

EMT2MetinSocketItemResult UMT2InventoryComponent::ApplyMetinSocketItem(int32 SourceSlot, int32 TargetSlot,
	bool bTargetEquipped, const FMT2ItemSlot& ExpectedSource, const FMT2ItemSlot& ExpectedTarget)
{
	if (!CanApplySocketItem(SourceSlot, TargetSlot, bTargetEquipped, ExpectedSource, ExpectedTarget))
	{
		return EMT2MetinSocketItemResult::Invalid;
	}
	const UMT2ItemMetinStoneTemplate* BrokenStone = ResolveBrokenStone();
	if (!BrokenStone)
	{
		return EMT2MetinSocketItemResult::MissingBrokenStoneTemplate;
	}
	FMT2ItemSlot StagedTarget = (bTargetEquipped ? Equipment : Slots)[TargetSlot];
	const UMT2ItemMetinSocketActionTemplate* SocketItem =
		Cast<UMT2ItemMetinSocketActionTemplate>(ResolveTemplate(Slots[SourceSlot].Vnum));
	const UMT2ItemTemplate* TargetTemplate = ResolveTemplate(StagedTarget.Vnum);
	if (!SocketItem || !TargetTemplate)
	{
		return EMT2MetinSocketItemResult::Incompatible;
	}

	FMT2MetinSocketActionPlan Plan;
	const EMT2MetinSocketItemResult Result =
		SocketItem->PlanSocketAction(StagedTarget, *TargetTemplate, *BrokenStone, Plan);
	if (Result != EMT2MetinSocketItemResult::Success)
	{
		return Result;
	}
	TArray<TPair<FMT2ItemSlot, int32>> ReceivedStones;
	if (!DeliverSocketStones(Plan.ReturnedStoneVnums, ReceivedStones))
	{
		return EMT2MetinSocketItemResult::CannotReturnStone;
	}
	StagedTarget.EditMetinSockets() = MoveTemp(Plan.Sockets);
	CommitSocketItem(SourceSlot, TargetSlot, bTargetEquipped, MoveTemp(StagedTarget));
	// Listeners may use or move items, so they run only once the transaction is complete.
	for (const TPair<FMT2ItemSlot, int32>& Stone : ReceivedStones)
	{
		NotifyItemReceived(Stone.Key, Stone.Value);
	}
	return Result;
}

bool UMT2InventoryComponent::DeliverSocketStones(
	const TArray<int32>& StoneVnums, TArray<TPair<FMT2ItemSlot, int32>>& OutReceived)
{
	AMT2PlayerCharacter* Character = CastChecked<AMT2PlayerCharacter>(GetOwner());
	AMT2PlayerState* PlayerState = Character->GetPlayerState<AMT2PlayerState>();
	TArray<FMT2ItemSlot> InventoryBefore = Slots;
	TArray<AMT2WorldItem*> OverflowDrops;
	const auto RollBack = [this, &InventoryBefore, &OverflowDrops]()
	{
		Slots = MoveTemp(InventoryBefore);
		for (AMT2WorldItem* SpawnedDrop : OverflowDrops)
		{
			if (IsValid(SpawnedDrop)) { SpawnedDrop->Destroy(); }
		}
		// Adding a stone already notified listeners, so they must see the restored inventory.
		OnInventoryChanged.Broadcast();
		return false;
	};
	const FString OwnerId = AMT2WorldItem::ResolvePlayerIdentity(PlayerState);
	const FString OwnerName = PlayerState->GetCharacterName();
	for (const int32 StoneVnum : StoneVnums)
	{
		const UMT2ItemTemplate* StoneTemplate = ResolveTemplate(StoneVnum);
		if (!StoneTemplate)
		{
			return RollBack();
		}
		FMT2ItemSlot Reward(StoneVnum, StoneTemplate->MakeInstanceData());
		const int32 AddedCount = AddItemSlotPartialInternal(Reward, false);
		if (AddedCount > 0)
		{
			FMT2ItemSlot AddedReward = Reward;
			AddedReward.Count = AddedCount;
			OutReceived.Emplace(AddedReward, AddedCount);
		}
		Reward.Count -= AddedCount;
		if (Reward.Count > 0)
		{
			AMT2WorldItem* Drop = AMT2WorldItem::SpawnWorldItemInstance(
				GetWorld(), Character->GetActorLocation(), Reward, Character,
				OwnerId, OwnerName, UMT2GameplaySettings::Get().LootCrateOverflowOwnershipSeconds);
			if (!Drop)
			{
				return RollBack();
			}
			OverflowDrops.Add(Drop);
		}
	}
	return true;
}
