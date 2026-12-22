#pragma once

#include "Items/Templates/MT2ItemUseTemplate.h"
#include "MT2ItemUseTimeChargeFixedTemplate.generated.h"

// Dragon Soul elixir: used on a stone, it gives back a fixed amount of time.
UCLASS(Blueprintable)
class METIN2_API UMT2ItemUseTimeChargeFixedTemplate : public UMT2ItemUseTemplate
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dragon Soul", meta = (ClampMin = "0", Units = "s"))
	int32 ChargeSeconds = 0;
};

