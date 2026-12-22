#pragma once

#include "Items/Templates/MT2ItemUseTemplate.h"
#include "MT2ItemUseBindTemplate.generated.h"

/**
 * Legacy item-proto variant USE_BIND (ordinal 25).
 * Only the enum and parser name exist in the original server; it has no item binding.
 * It is intentionally inert; quests can still handle the item.
 */
UCLASS(Blueprintable)
class METIN2_API UMT2ItemUseBindTemplate : public UMT2ItemUseTemplate
{
	GENERATED_BODY()
};

