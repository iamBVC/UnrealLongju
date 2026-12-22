/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once
#include "Items/Use/MT2ItemActionTemplate.h"
#include "MT2HairDyeItemTemplate.generated.h"

// Legacy hair bleach (70201) and dyes (70202-70206): recolours the character's own hair.
UCLASS(Blueprintable)
class METIN2_API UMT2HairDyeItemTemplate : public UMT2ItemActionTemplate
{
	GENERATED_BODY()

public:
	virtual EMT2ItemUseExecution ExecuteUse(
		AMT2PlayerCharacter& Character, UMT2InventoryComponent& Inventory,
		int32 InventorySlot) const override;

	// Shape in the hair catalog; 0 restores the natural colour and skips the level wait.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hair", meta = (ClampMin = "0", ClampMax = "1000"))
	int32 HairShape = 0;

	// Levels the character must gain after one dye before the next.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hair", meta = (ClampMin = "0"))
	int32 LevelsBetweenDyes = 3;

	// Fully qualified quest flag holding the level of the last dye. The legacy name keeps imported characters valid.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hair")
	FName LastDyeLevelFlag = TEXT("dyeing_hair.last_dye_level");
};
