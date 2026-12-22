#pragma once

#include "Items/Templates/MT2ItemUseTemplate.h"
#include "MT2ItemUseSpecialTemplate.generated.h"

/**
 * Legacy item-proto variant USE_SPECIAL (ordinal 10).
 * Has no action of its own: the original decides per item. Items with a ported effect use a
 * dedicated class; the open ones are listed under C-096 in the item implementation tracker.
 */
UCLASS(Blueprintable)
class METIN2_API UMT2ItemUseSpecialTemplate : public UMT2ItemUseTemplate
{
	GENERATED_BODY()
};

