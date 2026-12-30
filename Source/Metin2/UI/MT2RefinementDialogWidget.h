/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "CoreMinimal.h"
#include "Items/MT2ItemTypes.h"
#include "UI/MT2UserWidget.h"
#include "MT2RefinementDialogWidget.generated.h"

class AMT2Npc;
class UButton;
class UContentWidget;
class UMT2ItemCellWidget;
class UMT2RefinementMaterialWidget;
class UMT2TitleBarWidget;
class UPanelWidget;
class UTextBlock;

// The old refinement dialog: the item as it will be, the materials, the price and the chance.
UCLASS(Abstract)
class METIN2_API UMT2RefinementDialogWidget : public UMT2UserWidget
{
	GENERATED_BODY()

public:
	void OpenRefinement(int32 TargetSlot, int32 ScrollSlot, AMT2Npc* Blacksmith);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnPreviewKeyDown(
		const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

private:
	UFUNCTION()
	void HandleConfirmClicked();

	UFUNCTION()
	void HandleCancelClicked();

	void CloseDialog();
	void RebuildPreview();

	int32 PendingTargetSlot = INDEX_NONE;
	int32 PendingScrollSlot = INDEX_NONE;
	TWeakObjectPtr<AMT2Npc> PendingBlacksmith;
	bool bInteractionLocked = false;

	// Used instead of the colour of CostText when the player does not have enough Yang.
	UPROPERTY(EditAnywhere, Category = "Refinement")
	FLinearColor MissingColor = FLinearColor::FromSRGBColor(FColor(230, 121, 118));

	UPROPERTY(EditAnywhere, Category = "Refinement")
	TSubclassOf<UMT2RefinementMaterialWidget> MaterialClass;

	UPROPERTY(meta = (BindWidget)) TObjectPtr<UMT2TitleBarWidget> TitleBarWidget;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UMT2ItemCellWidget> ResultCell;
	// Holds the tooltip of the item as it will be.
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UContentWidget> ResultTooltip;
	// One MaterialClass for each material.
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UPanelWidget> MaterialsBox;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UTextBlock> CostText;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UTextBlock> ChanceText;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UTextBlock> FailureText;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> ConfirmButton;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> CancelButton;

	FSlateColor CostColor;
};
