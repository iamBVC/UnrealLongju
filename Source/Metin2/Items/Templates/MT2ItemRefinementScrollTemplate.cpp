/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "Items/Templates/MT2ItemRefinementScrollTemplate.h"

namespace
{
	// Legacy refine_proto set of the +9 weapons that turn into another weapon.
	constexpr int32 WeaponTransformationRefineSet = 501;
}

bool UMT2ItemRefinementScrollTemplate::CanRefine(const UMT2ItemTemplate& Target) const
{
	return Target.RefinementLevel >= MinimumTargetLevel && Target.RefinementLevel <= MaximumTargetLevel &&
		(bRefinesWeaponTransformations || Target.RefineSet != WeaponTransformationRefineSet);
}

int32 UMT2ItemRefinementScrollTemplate::GetSuccessPercent(const UMT2ItemTemplate& Target) const
{
	const int32 BasePercent = SuccessPercentByLevel.IsEmpty() ? Target.RefinementRecipe.SuccessPercent
		: SuccessPercentByLevel[FMath::Clamp(Target.RefinementLevel, 0, SuccessPercentByLevel.Num() - 1)];
	return FMath::Clamp(BasePercent + AdditionalSuccessPercent, 0, 100);
}


