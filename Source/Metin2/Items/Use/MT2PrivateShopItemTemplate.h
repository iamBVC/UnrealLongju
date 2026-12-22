/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once
#include "Items/Use/MT2ItemActionTemplate.h"
#include "MT2PrivateShopItemTemplate.generated.h"

// Legacy 50200 and 71049: open a private shop. A Bundle is used up when the shop opens; the Silk Bundle
// stays and remembers the prices of the last shops.
UCLASS(Blueprintable)
class METIN2_API UMT2PrivateShopItemTemplate : public UMT2ItemActionTemplate
{
	GENERATED_BODY()

public:
	virtual EMT2ItemUseExecution ExecuteUse(
		AMT2PlayerCharacter& Character, UMT2InventoryComponent& Inventory,
		int32 InventorySlot) const override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Private Shop")
	bool bRemembersPrices = false;
};
