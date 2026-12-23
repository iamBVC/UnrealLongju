/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "Items/Templates/MT2ItemUseInvisibilityTemplate.h"

UMT2ItemUseInvisibilityTemplate::UMT2ItemUseInvisibilityTemplate()
{
	UseSubType = EMT2UseSubType::Invisibility;
	EffectIdentity = FMT2AffectIdentifier::FromBuiltin(EMT2BuiltinAffect::Invisibility);
	EffectFlag = EMT2EffectFlag::Invisibility;
	DurationSeconds = 300;
}
