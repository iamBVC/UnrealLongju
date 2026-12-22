/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once
#include "Items/Use/MT2ItemActionTemplate.h"
#include "MT2ResourceRefillItemTemplate.generated.h"

UENUM(BlueprintType)
enum class EMT2RefillResource : uint8
{
	Health,
	Mana,
	Stamina
};

// Legacy bean, sugar and fruit cakes: fill one resource at once. A full resource still consumes the item.
UCLASS(Blueprintable)
class METIN2_API UMT2ResourceRefillItemTemplate : public UMT2ItemActionTemplate
{
	GENERATED_BODY()

public:
	virtual EMT2ItemUseExecution ExecuteUse(
		AMT2PlayerCharacter& Character, UMT2InventoryComponent& Inventory,
		int32 InventorySlot) const override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Refill")
	EMT2RefillResource Resource = EMT2RefillResource::Health;
};
