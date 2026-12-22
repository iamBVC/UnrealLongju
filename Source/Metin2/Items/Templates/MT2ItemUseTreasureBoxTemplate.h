#pragma once

#include "Items/Templates/MT2ItemUseTemplate.h"
#include "MT2ItemUseTreasureBoxTemplate.generated.h"

/**
 * Legacy item-proto variant USE_TREASURE_BOX (ordinal 4).
 * The original server breaks out of USE_TREASURE_BOX without an action. Openable boxes use
 * ITEM_TREASURE_BOX or ITEM_GIFTBOX.
 * It is intentionally inert; quests can still handle the item.
 */
UCLASS(Blueprintable)
class METIN2_API UMT2ItemUseTreasureBoxTemplate : public UMT2ItemUseTemplate
{
	GENERATED_BODY()
};

