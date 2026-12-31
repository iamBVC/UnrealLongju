/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "UI/MT2WindowWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/CanvasPanelSlot.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Items/MT2ItemTemplate.h"
#include "Items/MT2ItemUtils.h"
#include "Player/MT2PlayerState.h"
#include "UI/MT2AtlasButton.h"
#include "UI/MT2InventorySlotWidget.h"
#include "UI/MT2ItemTooltipWidget.h"
#include "UI/MT2QuestionWidget.h"
#include "UI/MT2TitleBarWidget.h"
#include "UI/MT2WidgetUtils.h"

#if WITH_EDITOR
void UMT2WindowWidget::ValidateCompiledWidgetTree(const UWidgetTree& BlueprintWidgetTree, IWidgetCompilerLog& CompileLog) const
{
	Super::ValidateCompiledWidgetTree(BlueprintWidgetTree, CompileLog);
	MT2WidgetUtils::ValidateNumbered(BlueprintWidgetTree, UMT2InventorySlotWidget::StaticClass(), TEXT("Slot"), GetSlotCount(), CompileLog);
}
#endif

void UMT2WindowWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	TitleBarWidget->OnCloseClicked.AddUniqueDynamic(this, &UMT2WindowWidget::HandleCloseClicked);
	MT2WidgetUtils::FindNumbered(*WidgetTree, TEXT("Slot"), GetSlotCount(), Slots);
	SetIsFocusable(true);
	SetVisibility(ESlateVisibility::Collapsed);
}

void UMT2WindowWidget::Open()
{
	TakeWidget();
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);
}

void UMT2WindowWidget::Close()
{
	QuestionWidget->Dismiss();
	SetVisibility(ESlateVisibility::Collapsed);
}

void UMT2WindowWidget::SetCell(int32 Cell, UTexture2D* Icon, UWidget* Tooltip, const FLinearColor& Tint, int32 Count, int32 HeightInCells)
{
	UMT2InventorySlotWidget* Widget = Slots[Cell];
	Widget->SetItemVisual(Icon, Count, NAME_None);
	Widget->SetIconTint(Tint);
	Widget->SetIconHeight(HeightInCells);
	for (int32 Row = 0; Row < (GetSlotColumns() > 0 ? HeightInCells : 1) && Slots.IsValidIndex(Cell + Row * GetSlotColumns()); ++Row)
	{
		Slots[Cell + Row * GetSlotColumns()]->SetToolTip(Tooltip);
	}
	// The icon of a tall item covers the slots below.
	if (UCanvasPanelSlot* Place = Cast<UCanvasPanelSlot>(Widget->Slot)) { Place->SetZOrder(HeightInCells > 1 ? 1 : 0); }
}

void UMT2WindowWidget::ShowItem(int32 Cell, const FMT2ItemSlot& Item, int64 Price)
{
	const UMT2ItemTemplate* Template = MT2ItemUtils::ResolveTemplate(this, Item.Vnum);
	if (!Template) { SetCell(Cell, nullptr); return; }
	const auto* Viewer = GetOwningPlayer() ? GetOwningPlayer()->GetPlayerState<AMT2PlayerState>() : nullptr;
	SetCell(Cell, Template->Icon.LoadSynchronous(), Viewer ? UMT2ItemTooltipWidget::Create(GetOwningPlayer(), Template,
		Item.Count, Viewer, Price, &Item.GetBonuses(), &Item.GetMetinSockets(), Item.GetSkillVnum(),
		Item.GetAutoRecoveryState().RemainingAmount, &Item.GetAccessorySockets(), &Item, Item.Vnum) : nullptr,
		FLinearColor::White, Item.Count, MT2ItemUtils::GetInventorySize(this, Item.Vnum));
}

void UMT2WindowWidget::HoldButton(UButton* Button, bool bHeld)
{
	if (UMT2AtlasButton* AtlasButton = Cast<UMT2AtlasButton>(Button))
	{
		AtlasButton->SetHeld(bHeld);
		return;
	}
	const FButtonStyle& Authored = AuthoredStyles.FindOrAdd(Button, Button->GetStyle());
	FButtonStyle Style = Authored;
	if (bHeld) { Style.SetNormal(Authored.Pressed).SetHovered(Authored.Pressed); }
	Button->SetStyle(Style);
}

FReply UMT2WindowWidget::NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() != EKeys::Escape || !IsOpen()) { return Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent); }
	if (QuestionWidget->IsAsking()) { QuestionWidget->Refuse(); }
	else { Close(); }
	return FReply::Handled();
}

FReply UMT2WindowWidget::NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	const FVector2D Mouse = InMouseEvent.GetScreenSpacePosition();
	const FKey Button = InMouseEvent.GetEffectingButton();
	const bool bOverQuestion = QuestionWidget->IsAsking() && QuestionWidget->GetCachedGeometry().IsUnderLocation(Mouse);
	if ((Button == EKeys::LeftMouseButton || Button == EKeys::RightMouseButton) && !bOverQuestion)
	{
		const int32 Cell = Slots.IndexOfByPredicate([&Mouse](const UMT2InventorySlotWidget* Widget)
			{ return Widget->IsVisible() && Widget->GetCachedGeometry().IsUnderLocation(Mouse); });
		if (Cell != INDEX_NONE)
		{
			HandleCellClicked(Cell, Button == EKeys::RightMouseButton);
			return FReply::Handled();
		}
	}
	return Super::NativeOnPreviewMouseButtonDown(InGeometry, InMouseEvent);
}

FReply UMT2WindowWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton &&
		TitleBarWidget->GetCachedGeometry().IsUnderLocation(InMouseEvent.GetScreenSpacePosition()))
	{
		bDragging = true;
		DragStartMouse = InMouseEvent.GetScreenSpacePosition();
		DragStartTranslation = WindowPanel->GetRenderTransform().Translation;
		return FReply::Handled().CaptureMouse(TakeWidget());
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

FReply UMT2WindowWidget::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (!bDragging || !HasMouseCapture()) { return Super::NativeOnMouseMove(InGeometry, InMouseEvent); }
	WindowPanel->SetRenderTranslation(DragStartTranslation + (InMouseEvent.GetScreenSpacePosition() - DragStartMouse) /
		FMath::Max(InGeometry.Scale, UE_SMALL_NUMBER));
	return FReply::Handled();
}

FReply UMT2WindowWidget::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (!bDragging || InMouseEvent.GetEffectingButton() != EKeys::LeftMouseButton) { return Super::NativeOnMouseButtonUp(InGeometry, InMouseEvent); }
	bDragging = false;
	return FReply::Handled().ReleaseMouseCapture();
}
