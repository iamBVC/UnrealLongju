/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "Items/Use/MT2ItemActionTemplate.h"
#include "MT2ItemUseTalismanTemplate.generated.h"

struct FMT2ItemInstanceData;
struct FMT2QuestMapDefinition;

UENUM(BlueprintType)
enum class EMT2TeleportScrollKind : uint8
{
	// Declared by the original data without any behavior.
	None,
	// Goes to the town point of the current map and remembers where it was used, for one return trip.
	Town,
	// The first use remembers the position, the second one goes back to it.
	Location
};

/**
 * Legacy USE_TALISMAN (ordinal 1). A remembered position is stored in item sockets 0 and 1 as legacy
 * global coordinates, so it is saved with the item and identifies the map.
 */
UCLASS(Blueprintable)
class METIN2_API UMT2ItemUseTalismanTemplate : public UMT2ItemActionTemplate
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Teleport")
	EMT2TeleportScrollKind Kind = EMT2TeleportScrollKind::None;

	// Share of maximum health needed for every use, and spent by a teleport.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Teleport", meta = (ClampMin = "0", ClampMax = "100", Units = "%"))
	int32 HealthCostPercent = 30;

	// The cost never brings health below this share of the maximum.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Teleport", meta = (ClampMin = "0", ClampMax = "100", Units = "%"))
	int32 MinimumHealthPercent = 10;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Teleport", meta = (ClampMin = "0", Units = "cm"))
	float MinimumDistance = 5000.0f;

	// The original server never sends scrolls to quests, whose handlers would swallow the teleport.
	virtual bool ExecuteBeforeQuestItemUse() const override { return true; }
	virtual EMT2ItemUseExecution ExecuteUse(AMT2PlayerCharacter& Character, UMT2InventoryComponent& Inventory,
		int32 InventorySlot) const override;

	// Null while the item remembers nothing, or when its position is on no known map.
	static const FMT2QuestMapDefinition* FindRememberedMap(const FMT2ItemInstanceData& Item, FVector2D& OutPosition);

private:
	bool RememberPosition(AMT2PlayerCharacter& Character, UMT2InventoryComponent& Inventory,
		int32 InventorySlot, const FMT2QuestMapDefinition& Map) const;
	EMT2ItemUseExecution ReturnToPosition(AMT2PlayerCharacter& Character, UMT2InventoryComponent& Inventory,
		int32 InventorySlot, const FMT2QuestMapDefinition& CurrentMap, float HealthCost) const;
};
