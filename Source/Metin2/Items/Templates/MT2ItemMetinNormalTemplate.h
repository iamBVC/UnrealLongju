#pragma once

#include "Items/Templates/MT2ItemMetinStoneTemplate.h"
#include "MT2ItemMetinNormalTemplate.generated.h"

/**
 * Legacy item-proto variant METIN_NORMAL (ordinal 0).
 * Attachment rules are shared by UMT2ItemMetinStoneTemplate. The required socket grade comes from
 * legacy VALUE2, not from this subtype.
 */
UCLASS(Blueprintable)
class METIN2_API UMT2ItemMetinNormalTemplate : public UMT2ItemMetinStoneTemplate
{
	GENERATED_BODY()
};

