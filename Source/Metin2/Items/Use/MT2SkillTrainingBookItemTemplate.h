/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once
#include "Items/Use/MT2ItemActionTemplate.h"
#include "Player/MT2PlayerTypes.h"
#include "MT2SkillTrainingBookItemTemplate.generated.h"

class UMT2SkillDefinition;

// Legacy training manuals for support skills: leadership, combo, languages, polymorph, mining and horse
// summoning. The template owns the book's own limits; UMT2SkillComponent owns the read itself.
UCLASS(Blueprintable)
class METIN2_API UMT2SkillTrainingBookItemTemplate : public UMT2ItemActionTemplate
{
	GENERATED_BODY()

public:
	virtual EMT2ItemUseExecution ExecuteUse(
		AMT2PlayerCharacter& Character, UMT2InventoryComponent& Inventory,
		int32 InventorySlot) const override;

	// Unset when the source game has no such skill: the book is then refused and kept.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Training Book")
	TObjectPtr<UMT2SkillDefinition> TrainedSkill;

	// Chance that one read raises the skill. Zero uses the mastery-book rules instead: the project's
	// success chance and experience cost, with more successful reads needed at each level after 20.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Training Book", meta = (ClampMin = "0", ClampMax = "100"))
	int32 SuccessChancePercent = 0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Training Book", meta = (ClampMin = "0"))
	int32 MinimumSkillLevel = 0;

	// The book is useless from this skill level on.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Training Book", meta = (ClampMin = "0"))
	int32 SkillLevelLimit = 40;

	// Character level needed to read, indexed by the current skill level; the last entry covers the rest.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Training Book")
	TArray<int32> RequiredCharacterLevels;

	// Language books: characters of this empire already speak it.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Training Book")
	EMT2Empire NativeEmpire = EMT2Empire::None;
};
