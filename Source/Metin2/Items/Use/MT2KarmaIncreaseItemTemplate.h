/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once
#include "Items/Use/MT2ItemActionTemplate.h"
#include "MT2KarmaIncreaseItemTemplate.generated.h"

// Legacy Fruit of Life (71107): raises karma up to its maximum, once per cooldown.
UCLASS(Blueprintable)
class METIN2_API UMT2KarmaIncreaseItemTemplate : public UMT2ItemActionTemplate
{
	GENERATED_BODY()

public:
	virtual EMT2ItemUseExecution ExecuteUse(
		AMT2PlayerCharacter& Character, UMT2InventoryComponent& Inventory,
		int32 InventorySlot) const override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Karma", meta = (ClampMin = "0"))
	int32 KarmaGranted = 0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Karma", meta = (ClampMin = "0", Units = "Hours"))
	int32 CooldownHours = 0;

	// Fully qualified quest flag holding the last use as Unix time. The legacy name keeps imported characters valid.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Karma")
	FName LastUseFlag = TEXT("mythical_peach.last_use_time");
};
