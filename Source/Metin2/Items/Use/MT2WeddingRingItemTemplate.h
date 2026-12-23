/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/


#pragma once

#include "Items/Use/MT2ItemActionTemplate.h"
#include "MT2WeddingRingItemTemplate.generated.h"

// Legacy 70302: takes an engaged or married player to the partner, for a part of the maximum SP.
// The ring is not used up. The rules are in UMT2MarriageSubsystem::TeleportToSpouse.
UCLASS(Blueprintable)
class METIN2_API UMT2WeddingRingItemTemplate : public UMT2ItemActionTemplate
{
	GENERATED_BODY()

public:
	virtual EMT2ItemUseExecution ExecuteUse(
		AMT2PlayerCharacter& Character, UMT2InventoryComponent& Inventory,
		int32 InventorySlot) const override;
};
