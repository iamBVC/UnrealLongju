#pragma once

#include "Items/Templates/MT2ItemUseTemplate.h"
#include "MT2ItemUseTimeChargePercentTemplate.generated.h"

// Dragon Soul elixir: used on a stone, it gives back a share of the stone's full time.
UCLASS(Blueprintable)
class METIN2_API UMT2ItemUseTimeChargePercentTemplate : public UMT2ItemUseTemplate
{
	GENERATED_BODY()

public:
	// Zero: every item carries its own charge, as extracted Dragon Hearts do.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dragon Soul", meta = (ClampMin = "0", ClampMax = "100", Units = "Percent"))
	int32 ChargePercent = 0;

	int32 GetCharge(const FMT2ItemInstanceData& Item) const;
};

