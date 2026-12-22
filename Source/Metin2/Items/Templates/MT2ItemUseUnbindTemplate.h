#pragma once

#include "Items/Templates/MT2ItemUseTemplate.h"
#include "MT2ItemUseUnbindTemplate.generated.h"

/**
 * Legacy item-proto variant USE_UNBIND (ordinal 26).
 * Only the enum and parser name exist in the original server; it has no item binding.
 * It is intentionally inert; quests can still handle the item.
 */
UCLASS(Blueprintable)
class METIN2_API UMT2ItemUseUnbindTemplate : public UMT2ItemUseTemplate
{
	GENERATED_BODY()
};

