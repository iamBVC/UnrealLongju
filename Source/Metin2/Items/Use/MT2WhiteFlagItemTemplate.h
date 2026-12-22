/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once
#include "Items/Use/MT2ItemActionTemplate.h"
#include "MT2WhiteFlagItemTemplate.generated.h"

// Legacy 70008: every monster chasing the player forgets them and none notices them for a moment.
// Attacking or casting a skill ends the protection early.
UCLASS(Blueprintable)
class METIN2_API UMT2WhiteFlagItemTemplate : public UMT2ItemActionTemplate
{
	GENERATED_BODY()

public:
	virtual EMT2ItemUseExecution ExecuteUse(
		AMT2PlayerCharacter& Character, UMT2InventoryComponent& Inventory,
		int32 InventorySlot) const override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "White Flag", meta = (ClampMin = "1", Units = "s"))
	int32 DurationSeconds = 5;
};
