/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once
#include "Items/MT2ItemTemplate.h"
#include "MT2ItemExtractTemplate.generated.h"

UCLASS(Blueprintable)
class METIN2_API UMT2ItemExtractTemplate : public UMT2ItemTemplate
{
	GENERATED_BODY()

public:
	// Multiplies the chance or the yield of the extraction: 10 turns 50% into 55%.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dragon Soul", meta = (ClampMin = "0", Units = "Percent"))
	int32 BonusPercent = 0;
};
