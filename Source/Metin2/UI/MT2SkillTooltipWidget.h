/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "CoreMinimal.h"
#include "UI/MT2TooltipWidget.h"
#include "MT2SkillTooltipWidget.generated.h"

class UMT2SkillDefinition;

// Hover popup for skill icons (skill page + quickbar), laid out like the old uitooltip.py
// SetSkillNew: grade name, required level, description, then the current level's affects (attack
// power / heal, buffs, duration, cooldown, SP or HP cost) followed by a greyed preview of the next
// level, and the skill requirements. Refill it with SetSkill whenever level changes.
UCLASS(Abstract)
class METIN2_API UMT2SkillTooltipWidget : public UMT2TooltipWidget
{
	GENERATED_BODY()

public:
	void SetSkill(const UMT2SkillDefinition* Definition, int32 SkillLevel);

private:
	void AppendLevelLimit(const UMT2SkillDefinition* Definition);
	// One level's worth of lines (affects, duration, cooldown, cost), lit for the current level and
	// greyed for the next-level preview.
	void AppendLevelBlock(const UMT2SkillDefinition* Definition, int32 Level, const FLinearColor& Color);
	void AppendRequirements(const UMT2SkillDefinition* Definition);

	// Colours of uitooltip.py.
	UPROPERTY(EditAnywhere, Category = "Tooltip|Colors") FLinearColor TitleColor = FLinearColor::FromSRGBColor(FColor(242, 231, 193));
	UPROPERTY(EditAnywhere, Category = "Tooltip|Colors") FLinearColor BodyColor = FLinearColor::FromSRGBColor(FColor(194, 194, 194));
	UPROPERTY(EditAnywhere, Category = "Tooltip|Colors") FLinearColor NextLevelColor = FLinearColor::FromSRGBColor(FColor(230, 121, 118));
	UPROPERTY(EditAnywhere, Category = "Tooltip|Colors") FLinearColor NegativeColor = FLinearColor::FromSRGBColor(FColor(230, 121, 118));
	UPROPERTY(EditAnywhere, Category = "Tooltip|Colors") FLinearColor RequirementColor = FLinearColor::FromSRGBColor(FColor(142, 194, 146));
};
