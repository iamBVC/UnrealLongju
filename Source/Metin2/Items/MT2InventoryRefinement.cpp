/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "Items/Templates/MT2ItemRefinementScrollTemplate.h"

#include "Items/MT2InventoryComponent.h"

#include "Characters/MT2PlayerCharacter.h"
#include "Components/MT2HealthComponent.h"
#include "Config/MT2GameplaySettings.h"
#include "Items/MT2ItemTemplate.h"
#include "Items/Templates/MT2ItemMetinStoneTemplate.h"
#include "Items/Templates/MT2ItemUseCleanSocketTemplate.h"
#include "Player/MT2PlayerState.h"
#include "Trade/MT2TradeComponent.h"

namespace
{
	// Legacy TransformRefineItem: a refined item loses its broken stones, as with a socket cleaner.
	void RemoveBrokenStones(FMT2ItemSlot& Item, const UMT2ItemTemplate& Template)
	{
		const UClass* BrokenClass = UMT2GameplaySettings::Get().BrokenMetinStoneTemplate.LoadSynchronous();
		const auto* Broken = BrokenClass ? Cast<UMT2ItemMetinStoneTemplate>(BrokenClass->GetDefaultObject()) : nullptr;
		FMT2MetinSocketActionPlan Plan;
		if (Broken && GetDefault<UMT2ItemUseCleanSocketTemplate>()->PlanSocketAction(Item, Template, *Broken, Plan) ==
			EMT2MetinSocketItemResult::Success)
		{
			Item.EditMetinSockets() = MoveTemp(Plan.Sockets);
		}
	}
}

int32 UMT2InventoryComponent::CountItemByVnum(int32 Vnum) const
{
	int32 Total = 0;
	for (int32 Index = 0; Index < Slots.Num(); ++Index)
	{
		const FMT2ItemSlot& Slot = Slots[Index];
		if (!Slot.IsEmpty() && Slot.Vnum == Vnum && !IsOnSale(Index))
		{
			Total += Slot.Count;
		}
	}
	return Total;
}

bool UMT2InventoryComponent::CanRefineItem(int32 TargetSlot) const
{
	if (!Slots.IsValidIndex(TargetSlot) || Slots[TargetSlot].IsEmpty())
	{
		return false;
	}
	const UMT2ItemTemplate* CurrentTemplate = ResolveTemplate(Slots[TargetSlot].Vnum);
	return CurrentTemplate && CurrentTemplate->GetRefinedVnum() > 0 &&
		CurrentTemplate->RefinementRecipe.IsValid() &&
		ResolveTemplate(CurrentTemplate->GetRefinedVnum()) != nullptr;
}

EMT2RefinementResult UMT2InventoryComponent::RefineItem(int32 TargetSlot, int32 ScrollSlot, bool bMoneyOnly)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || !Slots.IsValidIndex(TargetSlot) ||
		Slots[TargetSlot].IsEmpty() || TargetSlot == ScrollSlot || !CanRefineItem(TargetSlot))
	{
		return EMT2RefinementResult::Invalid;
	}

	const UMT2ItemTemplate* CurrentTemplate = ResolveTemplate(Slots[TargetSlot].Vnum);
	const UMT2ItemTemplate* FutureTemplate =
		CurrentTemplate ? ResolveTemplate(CurrentTemplate->GetRefinedVnum()) : nullptr;
	if (!CurrentTemplate || !FutureTemplate)
	{
		return EMT2RefinementResult::Invalid;
	}

	const auto* OwnerCharacter = Cast<AMT2PlayerCharacter>(GetOwner());
	const auto* OwnerHealth = OwnerCharacter ? OwnerCharacter->GetHealthComponent() : nullptr;
	const auto* OwnerState = OwnerCharacter ? OwnerCharacter->GetPlayerState<AMT2PlayerState>() : nullptr;
	if (!OwnerHealth || OwnerHealth->IsDead() || !OwnerState ||
		IsOwnerTradingOrSelling())
	{
		return EMT2RefinementResult::Invalid;
	}

	const UMT2ItemRefinementScrollTemplate* ScrollTemplate = nullptr;
	if (ScrollSlot != INDEX_NONE)
	{
		if (!Slots.IsValidIndex(ScrollSlot) || Slots[ScrollSlot].IsEmpty())
		{
			return EMT2RefinementResult::Invalid;
		}
		ScrollTemplate =
			Cast<UMT2ItemRefinementScrollTemplate>(ResolveTemplate(Slots[ScrollSlot].Vnum));
		if (!ScrollTemplate)
		{
			return EMT2RefinementResult::Invalid;
		}
		if (!ScrollTemplate->CanRefine(*CurrentTemplate))
		{
			return EMT2RefinementResult::ScrollNotAllowed;
		}
	}

	const int32 ConsumedScrollSlot = ScrollTemplate &&
		Slots[ScrollSlot].Count == 1 ? ScrollSlot : INDEX_NONE;
	if (!CanPlaceAt(TargetSlot, GetItemSize(FutureTemplate->Vnum), TargetSlot, ConsumedScrollSlot))
	{
		return EMT2RefinementResult::NoInventorySpace;
	}

	const FMT2RefinementRecipe& Recipe = CurrentTemplate->RefinementRecipe;
	const auto CountMaterial = [this, TargetSlot, ScrollSlot](int32 Vnum)
	{
		int32 Total = 0;
		for (int32 SlotIndex = 0; SlotIndex < Slots.Num(); ++SlotIndex)
		{
			if (SlotIndex != TargetSlot && SlotIndex != ScrollSlot &&
				!Slots[SlotIndex].IsEmpty() && Slots[SlotIndex].Vnum == Vnum)
			{
				Total += Slots[SlotIndex].Count;
			}
		}
		return Total;
	};
	if (!bMoneyOnly) for (const FMT2RefinementMaterial& Material : Recipe.Materials)
	{
		if (CountMaterial(Material.GetItemVnum()) < Material.Count)
		{
			return EMT2RefinementResult::MissingMaterials;
		}
	}

	AMT2PlayerCharacter* Character = Cast<AMT2PlayerCharacter>(GetOwner());
	AMT2PlayerState* PlayerState = Character ? Character->GetPlayerState<AMT2PlayerState>() : nullptr;
	if (!PlayerState || PlayerState->GetYang() < Recipe.YangCost)
	{
		return EMT2RefinementResult::NotEnoughYang;
	}

	const auto RemoveMaterial = [this, TargetSlot, ScrollSlot](int32 Vnum, int32 Count)
	{
		for (int32 SlotIndex = 0; SlotIndex < Slots.Num() && Count > 0; ++SlotIndex)
		{
			FMT2ItemSlot& Slot = Slots[SlotIndex];
			if (SlotIndex == TargetSlot || SlotIndex == ScrollSlot ||
				Slot.IsEmpty() || Slot.Vnum != Vnum)
			{
				continue;
			}
			const int32 Removed = FMath::Min(Slot.Count, Count);
			Slot.Count -= Removed;
			Count -= Removed;
			if (Slot.Count <= 0)
			{
				Slot = FMT2ItemSlot();
			}
		}
	};
	if (!bMoneyOnly) for (const FMT2RefinementMaterial& Material : Recipe.Materials)
	{
		RemoveMaterial(Material.GetItemVnum(), Material.Count);
	}
	if (ScrollTemplate)
	{
		--Slots[ScrollSlot].Count;
		if (Slots[ScrollSlot].Count <= 0)
		{
			Slots[ScrollSlot] = FMT2ItemSlot();
		}
	}
	PlayerState->AddYang(-Recipe.YangCost);

	const int32 SuccessChance = ScrollTemplate
		? ScrollTemplate->GetSuccessPercent(*CurrentTemplate) : FMath::Clamp(Recipe.SuccessPercent, 0, 100);
	EMT2RefinementResult Result = EMT2RefinementResult::Success;
	if (FMath::RandRange(1, 100) <= SuccessChance)
	{
		Slots[TargetSlot].Vnum = FutureTemplate->Vnum;
		Slots[TargetSlot].Template = FutureTemplate->GetClass();
		RemoveBrokenStones(Slots[TargetSlot], *FutureTemplate);
	}
	else if (!ScrollTemplate)
	{
		Slots[TargetSlot] = FMT2ItemSlot();
		Result = EMT2RefinementResult::FailedDestroyed;
	}
	else if (ScrollTemplate->bKeepsLevelOnFailure)
	{
		Result = EMT2RefinementResult::FailedUnchanged;
	}
	else if (CurrentTemplate->RefinementLevel > 0 && CurrentTemplate->GetPreviousRefinedVnum() > 0)
	{
		Slots[TargetSlot].Vnum = CurrentTemplate->GetPreviousRefinedVnum();
		if (const auto* Previous = ResolveTemplate(Slots[TargetSlot].Vnum))
		{
			Slots[TargetSlot].Template = Previous->GetClass();
			RemoveBrokenStones(Slots[TargetSlot], *Previous);
		}
		Result = EMT2RefinementResult::FailedDowngraded;
	}
	else
	{
		Result = EMT2RefinementResult::FailedAtMinimum;
	}

	OnInventoryChanged.Broadcast();
	return Result;
}
