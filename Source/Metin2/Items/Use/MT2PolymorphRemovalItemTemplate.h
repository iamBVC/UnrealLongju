/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once
#include "Items/Use/MT2ItemActionTemplate.h"
#include "MT2PolymorphRemovalItemTemplate.generated.h"

// Legacy 71092: ends the polymorph of the selected character, or of the user when nothing is selected.
// The original server never consumes it.
UCLASS(Blueprintable)
class METIN2_API UMT2PolymorphRemovalItemTemplate : public UMT2ItemActionTemplate
{
	GENERATED_BODY()

public:
	virtual EMT2ItemUseExecution ExecuteUse(
		AMT2PlayerCharacter& Character, UMT2InventoryComponent& Inventory,
		int32 InventorySlot) const override;
};
