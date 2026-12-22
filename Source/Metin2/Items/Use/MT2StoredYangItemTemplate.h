/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once
#include "Items/Use/MT2ItemActionTemplate.h"
#include "MT2StoredYangItemTemplate.generated.h"

// Legacy 50026: pays out the Yang written on the item itself (its first saved value).
UCLASS(Blueprintable)
class METIN2_API UMT2StoredYangItemTemplate : public UMT2ItemActionTemplate
{
	GENERATED_BODY()

public:
	virtual EMT2ItemUseExecution ExecuteUse(
		AMT2PlayerCharacter& Character, UMT2InventoryComponent& Inventory,
		int32 InventorySlot) const override;
};
