/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "CoreMinimal.h"
#include "Styling/SlateTypes.h"
#include "UI/MT2UserWidget.h"
#include "MT2WindowWidget.generated.h"

class UButton;
class UMT2InventorySlotWidget;
class UMT2QuestionWidget;
class UMT2TitleBarWidget;
class UTexture2D;
struct FMT2ItemSlot;

// Behaviour shared by the item windows: opening, dragging by the title bar, item slots and a question. The layout,
// the pictures and the captions are those of the Widget Blueprint, whose slots are called Slot00, Slot01 and so on.
UCLASS(Abstract)
class METIN2_API UMT2WindowWidget : public UMT2UserWidget
{
	GENERATED_BODY()

public:
	virtual void Open();
	virtual void Close();
	bool IsOpen() const { return GetVisibility() != ESlateVisibility::Collapsed; }

protected:
	virtual void NativeOnInitialized() override;
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
#if WITH_EDITOR
	// A Blueprint without one of the slots does not compile, as with any other bound widget.
	virtual void ValidateCompiledWidgetTree(const UWidgetTree& BlueprintWidgetTree, class IWidgetCompilerLog& CompileLog) const override;
#endif

	// How many slots the Blueprint must have.
	virtual int32 GetSlotCount() const { return 0; }
	// Slots in a row, for windows with items that cover several of them.
	virtual int32 GetSlotColumns() const { return 0; }
	// A tall item is reported by the cell under the mouse, not by its first one.
	virtual void HandleCellClicked(int32 Cell, bool bRightButton) {}

	void SetCell(int32 Cell, UTexture2D* Icon, UWidget* Tooltip = nullptr, const FLinearColor& Tint = FLinearColor::White,
		int32 Count = 1, int32 HeightInCells = 1);
	// The icon, the amount and the tooltip of an item, or nothing for an empty one.
	void ShowItem(int32 Cell, const FMT2ItemSlot& Item, int64 Price = 0);
	// The chosen button of a group keeps the pressed picture of its own style.
	void HoldButton(UButton* Button, bool bHeld);

	// The window without its question.
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UWidget> WindowPanel;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UMT2TitleBarWidget> TitleBarWidget;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UMT2QuestionWidget> QuestionWidget;

private:
	UFUNCTION() void HandleCloseClicked() { Close(); }

	UPROPERTY(Transient) TArray<TObjectPtr<UMT2InventorySlotWidget>> Slots;
	UPROPERTY(Transient) TMap<TObjectPtr<UButton>, FButtonStyle> AuthoredStyles;

	bool bDragging = false;
	FVector2D DragStartMouse = FVector2D::ZeroVector;
	FVector2D DragStartTranslation = FVector2D::ZeroVector;
};
