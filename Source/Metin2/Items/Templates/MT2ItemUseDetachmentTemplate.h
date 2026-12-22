/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "Items/Templates/MT2ItemMetinSocketActionTemplate.h"
#include "MT2ItemUseDetachmentTemplate.generated.h"

/**
 * Legacy USE_DETACHMENT (ordinal 14). Returns every stone from refineable equipment and leaves
 * those sockets broken, as in CHARACTER::RefineItem.
 */
UCLASS(Blueprintable)
class METIN2_API UMT2ItemUseDetachmentTemplate : public UMT2ItemMetinSocketActionTemplate
{
	GENERATED_BODY()

public:
	virtual EMT2MetinSocketItemResult PlanSocketAction(const FMT2ItemSlot& Target,
		const UMT2ItemTemplate& TargetTemplate, const UMT2ItemMetinStoneTemplate& BrokenStone,
		FMT2MetinSocketActionPlan& OutPlan) const override;
	virtual FText GetConfirmationText(const FText& SourceName, const FText& TargetName) const override;
};
