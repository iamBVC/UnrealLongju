#include "MT2ItemUseTimeChargePercentTemplate.h"

#include "Items/MT2ItemUtils.h"

int32 UMT2ItemUseTimeChargePercentTemplate::GetCharge(const FMT2ItemInstanceData& Item) const
{
	return FMath::Clamp(ChargePercent > 0 ? ChargePercent : MT2ItemUtils::GetNumericSocket(Item, 0), 0, 100);
}
