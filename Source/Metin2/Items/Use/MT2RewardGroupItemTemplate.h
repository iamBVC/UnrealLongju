/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once
#include "Items/Use/MT2ItemActionTemplate.h"
#include "Player/MT2PlayerTypes.h"
#include "MT2RewardGroupItemTemplate.generated.h"

class UMT2LootTable;

// Usable item that rolls a legacy special_item_group: Moon Treasure Chest, New Year pouch and the
// Valentine and White Day gifts.
UCLASS(Blueprintable)
class METIN2_API UMT2RewardGroupItemTemplate : public UMT2ItemActionTemplate
{
	GENERATED_BODY()

public:
	virtual EMT2ItemUseExecution ExecuteUse(
		AMT2PlayerCharacter& Character, UMT2InventoryComponent& Inventory,
		int32 InventorySlot) const override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Reward")
	TSubclassOf<UMT2LootTable> LootTable;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Reward")
	bool bRestrictSex = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Reward", meta = (EditCondition = "bRestrictSex"))
	EMT2CharacterSex RequiredSex = EMT2CharacterSex::Male;
};
