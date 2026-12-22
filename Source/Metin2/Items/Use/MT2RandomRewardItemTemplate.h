/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once
#include "Items/Use/MT2ItemActionTemplate.h"
#include "MT2RandomRewardItemTemplate.generated.h"

class UMT2ItemTemplate;

USTRUCT(BlueprintType)
struct METIN2_API FMT2RandomItemReward
{
	GENERATED_BODY()

	// Empty means the item is spent and nothing is found.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Reward")
	TSubclassOf<UMT2ItemTemplate> ItemTemplate;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Reward", meta = (ClampMin = "0"))
	int32 Weight = 0;
};

// Spends one item for one weighted outcome (legacy clam 27987 and poison bottle 27996).
UCLASS(Blueprintable)
class METIN2_API UMT2RandomRewardItemTemplate : public UMT2ItemActionTemplate
{
	GENERATED_BODY()

public:
	virtual EMT2ItemUseExecution ExecuteUse(
		AMT2PlayerCharacter& Character, UMT2InventoryComponent& Inventory,
		int32 InventorySlot) const override;
	int32 GetTotalWeight() const;
	// Roll is zero-based and below GetTotalWeight().
	const FMT2RandomItemReward* SelectReward(int32 Roll) const;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Reward")
	TArray<FMT2RandomItemReward> Rewards;
};
