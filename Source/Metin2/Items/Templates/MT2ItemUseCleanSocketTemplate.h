/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "Items/Templates/MT2ItemMetinSocketActionTemplate.h"
#include "MT2ItemUseCleanSocketTemplate.generated.h"

/**
 * Legacy USE_CLEAN_SOCKET (ordinal 17). Removes broken stones, moves the remaining contents
 * forward in order and reopens the freed sockets.
 */
UCLASS(Blueprintable)
class METIN2_API UMT2ItemUseCleanSocketTemplate : public UMT2ItemMetinSocketActionTemplate
{
	GENERATED_BODY()

public:
	virtual EMT2MetinSocketItemResult PlanSocketAction(const FMT2ItemSlot& Target,
		const UMT2ItemTemplate& TargetTemplate, const UMT2ItemMetinStoneTemplate& BrokenStone,
		FMT2MetinSocketActionPlan& OutPlan) const override;
	virtual FText GetConfirmationText(const FText& SourceName, const FText& TargetName) const override;
};
