#pragma once

#include "Items/Templates/MT2ItemUseTemplate.h"
#include "MT2ItemUsePutIntoRingSocketTemplate.generated.h"

/**
 * Legacy item-proto variant USE_PUT_INTO_RING_SOCKET (ordinal 30).
 * UseItemEx accepts this subtype in its item-on-target group, but no inner branch handles it.
 * It is intentionally inert; quests can still handle the item.
 */
UCLASS(Blueprintable)
class METIN2_API UMT2ItemUsePutIntoRingSocketTemplate : public UMT2ItemUseTemplate
{
	GENERATED_BODY()
};

