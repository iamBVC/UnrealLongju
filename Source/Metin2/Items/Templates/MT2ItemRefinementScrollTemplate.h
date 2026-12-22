/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once
#include "Items/Templates/MT2ItemUseTuningTemplate.h"
#include "MT2ItemRefinementScrollTemplate.generated.h"

/** Refines the item it is dropped on, with its own success chance, level range and failure rule. */
UCLASS(Blueprintable)
class METIN2_API UMT2ItemRefinementScrollTemplate : public UMT2ItemUseTuningTemplate
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Refinement",
		meta = (ClampMin = "0", ClampMax = "100", Units = "%"))
	int32 AdditionalSuccessPercent = 0;

	// Success chance for each level of the target, starting at +0; higher levels use the last entry.
	// Empty uses the chance of the target's own recipe.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Refinement",
		meta = (ClampMin = "0", ClampMax = "100"))
	TArray<int32> SuccessPercentByLevel;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Refinement", meta = (ClampMin = "0", ClampMax = "9"))
	int32 MinimumTargetLevel = 0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Refinement", meta = (ClampMin = "0", ClampMax = "9"))
	int32 MaximumTargetLevel = 9;

	// A failed attempt leaves the item as it was instead of lowering it by one level.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Refinement")
	bool bKeepsLevelOnFailure = false;

	// Allows the +9 weapons that turn into another weapon.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Refinement")
	bool bRefinesWeaponTransformations = false;

	bool CanRefine(const UMT2ItemTemplate& Target) const;
	int32 GetSuccessPercent(const UMT2ItemTemplate& Target) const;
};
