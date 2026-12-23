/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "Items/Templates/MT2ItemEquipmentTemplate.h"
#include "Items/Templates/MT2ItemPickTemplate.h"
#include "Items/Templates/MT2ItemRodTemplate.h"

#include "Items/MT2InventoryComponent.h"

#include "Characters/MT2PlayerCharacter.h"
#include "Fishing/MT2FishingComponent.h"
#include "Items/MT2InventoryLayout.h"
#include "Items/MT2ItemTemplate.h"
#include "Items/Templates/MT2ItemUniqueTemplate.h"
#include "Items/Templates/MT2ItemUniqueSpecialRideTemplate.h"
#include "Items/MT2ItemUtils.h"
#include "Marriage/MT2MarriageSubsystem.h"
#include "Mounts/MT2MountComponent.h"
#include "Player/MT2PlayerState.h"
#include "Player/MT2PlayerController.h"
#include "Stats/MT2PrimaryStatsComponent.h"

bool UMT2InventoryComponent::EquipItemFromSlot(int32 InventorySlot)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() ||
		!Slots.IsValidIndex(InventorySlot) || Slots[InventorySlot].IsEmpty())
	{
		return false;
	}
	if (IsRefusedByOwnShop(TEXT("You cannot use items while you have a private shop open."))) { return false; }
	const UMT2ItemTemplate* Template = ResolveTemplate(Slots[InventorySlot].Vnum);
	if (MT2ItemUtils::IsConsumableHairLook(Template)) return UseItem(InventorySlot);
	if (!CanEquipTemplate(Template))
	{
		return false;
	}
	if (const auto* Unique = Cast<UMT2ItemUniqueTemplate>(Template); Unique && GetWornUniqueItems().ContainsByPredicate(
		[Unique](const UMT2ItemUniqueTemplate* Worn) { return Worn->IsSameKind(*Unique); }))
	{
		const auto* Player = Cast<AMT2PlayerCharacter>(GetOwner());
		if (auto* Controller = Player ? Cast<AMT2PlayerController>(Player->GetController()) : nullptr)
		{
			Controller->SendSystemChatMessage(TEXT("You cannot wear two unique items of the same kind."));
		}
		return false;
	}
	if (const auto* Unique = Cast<UMT2ItemUniqueTemplate>(Template); Unique && Unique->MarriageBonus != EMT2MarriageBonus::None)
	{
		const auto* Player = Cast<AMT2PlayerCharacter>(GetOwner());
		UMT2MarriageSubsystem* Marriages = UMT2MarriageSubsystem::Get(Player);
		if (!Marriages || !Marriages->IsMarried(Player->GetPlayerState<AMT2PlayerState>()))
		{
			if (auto* Controller = Player ? Cast<AMT2PlayerController>(Player->GetController()) : nullptr)
			{
				Controller->SendSystemChatMessage(TEXT("Only married players can wear this item."));
			}
			return false;
		}
	}
	if (Cast<UMT2ItemUniqueSpecialRideTemplate>(Template))
	{
		const auto* Player = Cast<AMT2PlayerCharacter>(GetOwner());
		if (!Player || !Player->GetMountComponent() || !Player->GetMountComponent()->CanUseSeal()) return false;
	}
	const int32 WearPosition = GetWearPosition(Slots[InventorySlot].Vnum);
	if (!Equipment.IsValidIndex(WearPosition))
	{
		return false;
	}

	if (auto* Player = Cast<AMT2PlayerCharacter>(GetOwner())) { Player->GetFishingComponent()->CancelFishing(); }
	SettleAccessoryWear();
	const FMT2ItemSlot PreviouslyEquipped = Equipment[WearPosition];
	if (!PreviouslyEquipped.IsEmpty() &&
		!CanPlaceAt(InventorySlot, GetItemSize(PreviouslyEquipped.Vnum), InventorySlot))
	{
		return false;
	}
	Equipment[WearPosition] = Slots[InventorySlot];
	Slots[InventorySlot] = PreviouslyEquipped;
	MT2ItemUtils::StartLifetime(Equipment[WearPosition], Template, true);
	ScheduleAccessoryWear();
	OnInventoryChanged.Broadcast();
	OnEquipmentChanged.Broadcast();
	ProcessItemExpiry();
	if (const auto* Unique = Cast<UMT2ItemUniqueTemplate>(Template); Unique && !Unique->EquipEffect.IsNull())
	{
		if (auto* Player = Cast<AMT2PlayerCharacter>(GetOwner())) { Player->MulticastPlayEquipEffect(Unique->GetClass()); }
	}
	StartAutoRecoveryTimerIfNeeded();
	return true;
}

bool UMT2InventoryComponent::CanEquipTemplate(const UMT2ItemTemplate* Template) const
{
	if (!Cast<UMT2ItemEquipmentTemplate>(Template) && !Cast<UMT2ItemRodTemplate>(Template) && !Cast<UMT2ItemPickTemplate>(Template))
	{
		return false;
	}
	const AMT2PlayerCharacter* Character = Cast<AMT2PlayerCharacter>(GetOwner());
	const AMT2PlayerState* State = Character ? Character->GetPlayerState<AMT2PlayerState>() : nullptr;
	if (!State)
	{
		return true;
	}

	const FMT2CharacterAppearance& Appearance = State->GetCharacterAppearance();
	constexpr int32 AntiFemale = 1 << 0;
	constexpr int32 AntiMale = 1 << 1;
	if ((Appearance.Sex == EMT2CharacterSex::Female && (Template->AntiFlags & AntiFemale) != 0) ||
		(Appearance.Sex == EMT2CharacterSex::Male && (Template->AntiFlags & AntiMale) != 0))
	{
		return false;
	}
	const int32 RaceAntiFlag = 1 << (2 + static_cast<int32>(Appearance.Race));
	if ((Template->AntiFlags & RaceAntiFlag) != 0)
	{
		return false;
	}

	const UMT2PrimaryStatsComponent* PrimaryStats = Character->GetPrimaryStatsComponent();
	const FMT2PrimaryStats Stats = PrimaryStats
		? PrimaryStats->GetCalculatedStats() : FMT2PrimaryStats();
	for (const FMT2ItemLimit& Limit : Template->Limits)
	{
		const bool bSatisfied =
			(Limit.Type == EMT2ItemLimitType::Level && State->GetCharacterLevel() >= Limit.Value) ||
			(Limit.Type == EMT2ItemLimitType::Strength && Stats.Strength >= Limit.Value) ||
			(Limit.Type == EMT2ItemLimitType::Dexterity && Stats.Dexterity >= Limit.Value) ||
			(Limit.Type == EMT2ItemLimitType::Intelligence && Stats.Intelligence >= Limit.Value) ||
			(Limit.Type == EMT2ItemLimitType::Constitution && Stats.Constitution >= Limit.Value) ||
			Limit.Type == EMT2ItemLimitType::None ||
			static_cast<uint8>(Limit.Type) > static_cast<uint8>(EMT2ItemLimitType::Constitution);
		if (!bSatisfied)
		{
			return false;
		}
	}
	return true;
}

bool UMT2InventoryComponent::UnequipItem(int32 WearPosition)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() ||
		!Equipment.IsValidIndex(WearPosition) || Equipment[WearPosition].IsEmpty())
	{
		return false;
	}
	if (IsRefusedByOwnShop(TEXT("You cannot move items while you have a private shop open."))) { return false; }
	SettleAccessoryWear();
	const int32 Size = GetItemSize(Equipment[WearPosition].Vnum);
	if (WearPosition == 20 && MT2ItemUtils::IsConsumableHairLook(ResolveTemplate(Equipment[WearPosition].Vnum)))
	{
		if (auto* Player = Cast<AMT2PlayerCharacter>(GetOwner()))
			if (auto* State = Player->GetPlayerState<AMT2PlayerState>()) State->SetHairShape(0);
		DiscardEquippedHairLook();
		return true;
	}
	if (auto* Player = Cast<AMT2PlayerCharacter>(GetOwner())) { Player->GetFishingComponent()->CancelFishing(); }
	for (int32 TopSlot = 0; TopSlot < Slots.Num(); ++TopSlot)
	{
		if (Slots[TopSlot].IsEmpty() && CanPlaceAt(TopSlot, Size))
		{
			Slots[TopSlot] = Equipment[WearPosition];
			Equipment[WearPosition] = FMT2ItemSlot();
			ScheduleAccessoryWear();
			OnInventoryChanged.Broadcast();
			OnEquipmentChanged.Broadcast();
			return true;
		}
	}
	return false;
}

bool UMT2InventoryComponent::UnequipAllItems()
{
	if (!GetOwner() || !GetOwner()->HasAuthority() ||
		IsRefusedByOwnShop(TEXT("You cannot move items while you have a private shop open.")))
	{
		return false;
	}

	SettleAccessoryWear();
	TArray<FMT2ItemSlot> NewSlots = Slots;
	if (auto* Player = Cast<AMT2PlayerCharacter>(GetOwner())) { Player->GetFishingComponent()->CancelFishing(); }
	TArray<FMT2ItemSlot> NewEquipment = Equipment;
	auto IsOccupied = [this, &NewSlots](int32 Cell)
	{
		for (int32 Anchor = 0; Anchor < NewSlots.Num(); ++Anchor)
		{
			if (NewSlots[Anchor].IsEmpty()) continue;
			for (int32 Offset = 0; Offset < GetItemSize(NewSlots[Anchor].Vnum); ++Offset)
			{
				if (Anchor + Offset * MT2InventoryLayout::Columns == Cell) return true;
			}
		}
		return false;
	};
	auto CanPlace = [&NewSlots, &IsOccupied](int32 TopSlot, int32 Size)
	{
		if (!NewSlots.IsValidIndex(TopSlot) ||
			(TopSlot % PageSlotCount) / MT2InventoryLayout::Columns + Size > MT2InventoryLayout::Rows)
		{
			return false;
		}
		for (int32 Offset = 0; Offset < Size; ++Offset)
		{
			const int32 Cell = TopSlot + Offset * MT2InventoryLayout::Columns;
			if (!NewSlots.IsValidIndex(Cell) || IsOccupied(Cell)) return false;
		}
		return true;
	};

	bool bHadEquipment = false;
	for (FMT2ItemSlot& EquippedItem : NewEquipment)
	{
		if (EquippedItem.IsEmpty()) continue;
		bHadEquipment = true;
		const int32 Size = GetItemSize(EquippedItem.Vnum);
		int32 Destination = INDEX_NONE;
		for (int32 SlotIndex = 0; SlotIndex < NewSlots.Num(); ++SlotIndex)
		{
			if (NewSlots[SlotIndex].IsEmpty() && CanPlace(SlotIndex, Size))
			{
				Destination = SlotIndex;
				break;
			}
		}
		if (Destination == INDEX_NONE) return false;
		NewSlots[Destination] = EquippedItem;
		EquippedItem = FMT2ItemSlot();
	}

	if (bHadEquipment)
	{
		Slots = MoveTemp(NewSlots);
		Equipment = MoveTemp(NewEquipment);
		ScheduleAccessoryWear();
		OnInventoryChanged.Broadcast();
		OnEquipmentChanged.Broadcast();
	}
	return true;
}

bool UMT2InventoryComponent::ExtractRandomEquippedItem(FMT2ItemSlot& OutItem)
{
	OutItem = FMT2ItemSlot();
	if (!GetOwner() || !GetOwner()->HasAuthority()) return false;
	SettleAccessoryWear();
	TArray<int32> OccupiedSlots;
	for (int32 Index = 0; Index < Equipment.Num(); ++Index)
	{
		if (!Equipment[Index].IsEmpty()) OccupiedSlots.Add(Index);
	}
	if (OccupiedSlots.IsEmpty()) return false;
	if (auto* Player = Cast<AMT2PlayerCharacter>(GetOwner())) { Player->GetFishingComponent()->CancelFishing(); }
	const int32 WearPosition = OccupiedSlots[FMath::RandRange(0, OccupiedSlots.Num() - 1)];
	OutItem = Equipment[WearPosition];
	Equipment[WearPosition] = FMT2ItemSlot();
	ScheduleAccessoryWear();
	OnEquipmentChanged.Broadcast();
	return true;
}

TArray<const UMT2ItemUniqueTemplate*> UMT2InventoryComponent::GetWornUniqueItems() const
{
	TArray<const UMT2ItemUniqueTemplate*> Result;
	for (const FMT2ItemSlot& Item : Equipment)
	{
		const auto* Unique = Item.IsEmpty() ? nullptr : Cast<UMT2ItemUniqueTemplate>(ResolveTemplate(Item.Vnum));
		if (Unique && !Result.ContainsByPredicate([Unique](const UMT2ItemUniqueTemplate* Other)
			{ return Other->IsSameKind(*Unique); }))
		{
			Result.Add(Unique);
		}
	}
	return Result;
}

TArray<FMT2ItemSlot> UMT2InventoryComponent::ExtractDeathDrops()
{
	TArray<FMT2ItemSlot> Drops;
	if (!GetOwner() || !GetOwner()->HasAuthority()) return Drops;
	SettleAccessoryWear();
	for (FMT2ItemSlot& Item : Equipment)
	{
		const auto* Unique = Item.IsEmpty() ? nullptr : Cast<UMT2ItemUniqueTemplate>(ResolveTemplate(Item.Vnum));
		if (Unique && Unique->bLostInsteadOfEquipment)
		{
			Drops.Add(Item);
			Item = FMT2ItemSlot();
		}
	}
	if (!Drops.IsEmpty())
	{
		ScheduleAccessoryWear();
		OnEquipmentChanged.Broadcast();
	}
	else if (FMT2ItemSlot Random; ExtractRandomEquippedItem(Random))
	{
		Drops.Add(Random);
	}
	return Drops;
}
