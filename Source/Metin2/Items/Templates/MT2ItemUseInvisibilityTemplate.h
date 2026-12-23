/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "Items/Use/MT2TimedEffectItemTemplate.h"
#include "MT2ItemUseInvisibilityTemplate.generated.h"

// Legacy USE_INVISIBILITY (ordinal 13): nobody sees or selects the user, who can still move and fight.
// The original server ignores the item's own duration value and always uses 300 seconds.
UCLASS(Blueprintable)
class METIN2_API UMT2ItemUseInvisibilityTemplate : public UMT2TimedEffectItemTemplate
{
	GENERATED_BODY()

public:
	UMT2ItemUseInvisibilityTemplate();
};
