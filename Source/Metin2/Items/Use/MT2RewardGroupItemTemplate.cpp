/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "Items/Use/MT2RewardGroupItemTemplate.h"
#include "Characters/MT2PlayerCharacter.h"
#include "Items/MT2InventoryComponent.h"
#include "Items/MT2ItemUtils.h"
#include "Loot/MT2LootTable.h"
#include "Player/MT2PlayerController.h"
#include "Player/MT2PlayerState.h"

#define LOCTEXT_NAMESPACE "MT2RewardGroup"

EMT2ItemUseExecution UMT2RewardGroupItemTemplate::ExecuteUse(
	AMT2PlayerCharacter& Character, UMT2InventoryComponent& Inventory, int32 InventorySlot) const
{
	const AMT2PlayerState* State = Character.GetPlayerState<AMT2PlayerState>();
	const UMT2LootTable* Table = LootTable.GetDefaultObject();
	if (!Character.HasAuthority() || Inventory.GetOwner() != &Character || !State || !Table || !Table->HasValidRewards())
	{
		return EMT2ItemUseExecution::Rejected;
	}
	auto Say = [Controller = Cast<AMT2PlayerController>(Character.GetController())](const FText& Message)
	{
		if (Controller) Controller->SendSystemChatMessage(Message.ToString());
	};
	if (bRestrictSex && State->GetCharacterAppearance().Sex != RequiredSex)
	{
		Say(LOCTEXT("WrongSex", "You cannot open this item because it is meant for the opposite sex."));
		return EMT2ItemUseExecution::Rejected;
	}
	// Spend the item first so that its cell is free for the reward.
	if (!Inventory.ConsumeItemAtSlot(InventorySlot))
	{
		return EMT2ItemUseExecution::Rejected;
	}
	for (const FMT2LootTableResult& Result : Inventory.GrantLootTable(*Table))
	{
		switch (Result.Kind)
		{
		case EMT2LootCrateRewardKind::Yang:
			Say(FText::Format(LOCTEXT("Yang", "You received {0} Yang."), FText::AsNumber(Result.Amount)));
			break;
		case EMT2LootCrateRewardKind::Experience:
			Say(FText::Format(LOCTEXT("Experience", "You received {0} experience."), FText::AsNumber(Result.Amount)));
			break;
		case EMT2LootCrateRewardKind::Mobs:
			Say(LOCTEXT("Mobs", "Monsters came out of the box!"));
			break;
		case EMT2LootCrateRewardKind::Item:
			if (const UMT2ItemTemplate* Item = MT2ItemUtils::ResolveTemplate(&Inventory, Result.Item.Vnum))
			{
				Say(FText::Format(LOCTEXT("Item", "You found {0} x{1}."), Item->DisplayName, FText::AsNumber(Result.Item.Count)));
			}
			break;
		}
	}
	return EMT2ItemUseExecution::Accepted;
}

#undef LOCTEXT_NAMESPACE
