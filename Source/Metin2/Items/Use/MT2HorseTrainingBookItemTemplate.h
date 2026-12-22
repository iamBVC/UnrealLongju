/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once
#include "Items/Use/MT2ItemActionTemplate.h"
#include "MT2HorseTrainingBookItemTemplate.generated.h"

// Legacy riding manual (50060): a chance to earn one horse skill point.
UCLASS(Blueprintable)
class METIN2_API UMT2HorseTrainingBookItemTemplate : public UMT2ItemActionTemplate
{
	GENERATED_BODY()

public:
	virtual EMT2ItemUseExecution ExecuteUse(
		AMT2PlayerCharacter& Character, UMT2InventoryComponent& Inventory,
		int32 InventorySlot) const override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Training Book", meta = (ClampMin = "0", ClampMax = "100"))
	int32 SuccessChancePercent = 0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Training Book", meta = (ClampMin = "0"))
	int32 RequiredCharacterLevel = 50;
};
