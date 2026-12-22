#pragma once

#include "Items/Templates/MT2ItemUseTemplate.h"
#include "MT2ItemUseTuningTemplate.generated.h"

/**
 * Legacy item-proto variant USE_TUNING (ordinal 2).
 * Every imported item uses UMT2ItemRefinementScrollTemplate, which holds the rules.
 */
UCLASS(Blueprintable)
class METIN2_API UMT2ItemUseTuningTemplate : public UMT2ItemUseTemplate
{
	GENERATED_BODY()
};

