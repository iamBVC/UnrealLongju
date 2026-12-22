/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once
#include "Items/Templates/MT2ItemEquipmentTemplate.h"
#include "MT2ItemDragonSoulTemplate.generated.h"

UCLASS(Blueprintable)
class METIN2_API UMT2ItemDragonSoulTemplate : public UMT2ItemEquipmentTemplate
{
	GENERATED_BODY()

public:
	// Seconds a full stone lasts in an active set.
	int32 GetDuration() const;
};
