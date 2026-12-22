#pragma once

#include "Items/Templates/MT2ItemUseTemplate.h"
#include "MT2ItemUseMoveTemplate.generated.h"

/**
 * Legacy item-proto variant USE_MOVE (ordinal 3).
 * The original server breaks out of USE_MOVE without an action.
 * It is intentionally inert; quests can still handle the item.
 */
UCLASS(Blueprintable)
class METIN2_API UMT2ItemUseMoveTemplate : public UMT2ItemUseTemplate
{
	GENERATED_BODY()
};

