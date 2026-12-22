#pragma once

#include "Items/Templates/MT2ItemUseTemplate.h"
#include "MT2ItemUseBucketTemplate.generated.h"

/**
 * Legacy item-proto variant USE_BUCKET (ordinal 15).
 * Only the enum and parser name exist in the original server; UseItemEx has no branch for it.
 * It is intentionally inert; quests can still handle the item.
 */
UCLASS(Blueprintable)
class METIN2_API UMT2ItemUseBucketTemplate : public UMT2ItemUseTemplate
{
	GENERATED_BODY()
};

