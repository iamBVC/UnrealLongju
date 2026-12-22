/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "Items/Templates/MT2ItemUseDetachmentTemplate.h"
#include "MT2ItemMetinRemovalTemplate.generated.h"

UENUM(BlueprintType)
enum class EMT2MetinRemovalMode : uint8
{
	SingleStone,
	AllStones
};

/**
 * Imported removal scrolls. AllStones uses the USE_DETACHMENT rule; SingleStone is legacy item
 * 71109, which returns the last stone and reopens its socket. The importer selects the mode.
 */
UCLASS(Blueprintable)
class METIN2_API UMT2ItemMetinRemovalTemplate : public UMT2ItemUseDetachmentTemplate
{
	GENERATED_BODY()

public:
	virtual EMT2MetinSocketItemResult PlanSocketAction(const FMT2ItemSlot& Target,
		const UMT2ItemTemplate& TargetTemplate, const UMT2ItemMetinStoneTemplate& BrokenStone,
		FMT2MetinSocketActionPlan& OutPlan) const override;
	virtual FText GetConfirmationText(const FText& SourceName, const FText& TargetName) const override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Metin Removal")
	EMT2MetinRemovalMode RemovalMode = EMT2MetinRemovalMode::AllStones;
};
