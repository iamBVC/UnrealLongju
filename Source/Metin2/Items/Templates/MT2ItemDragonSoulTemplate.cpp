/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "Items/Templates/MT2ItemDragonSoulTemplate.h"

int32 UMT2ItemDragonSoulTemplate::GetDuration() const
{
	const FMT2ItemLimit* Limit = Limits.FindByPredicate(
		[](const FMT2ItemLimit& Entry) { return Entry.Type == EMT2ItemLimitType::TimerWhileEquipped; });
	return Limit ? FMath::Max(Limit->Value, 0) : 0;
}
