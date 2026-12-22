#pragma once

#include "Items/Templates/MT2ItemUseTemplate.h"
#include "MT2ItemUseMoneybagTemplate.generated.h"

/**
 * Legacy item-proto variant USE_MONEYBAG (ordinal 5).
 * The original server breaks out of USE_MONEYBAG without an action.
 * It is intentionally inert; quests can still handle the item.
 */
UCLASS(Blueprintable)
class METIN2_API UMT2ItemUseMoneybagTemplate : public UMT2ItemUseTemplate
{
	GENERATED_BODY()
};

