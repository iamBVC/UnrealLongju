/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "UI/MT2QuestDialogWidget.h"

#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBoxSlot.h"
#include "UI/MT2ThinBoard.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/EditableTextBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "InputCoreTypes.h"
#include "UI/MT2UIStyle.h"

namespace
{
	const FLinearColor DialogTitleColor = FLinearColor::FromSRGBColor(FColor(255, 230, 186));
	const FLinearColor DialogBodyColor = FLinearColor::White;
	constexpr float DialogLineHeight = 16.0f;

	// uiQuest.py BarButton: a translucent bar with its caption.
	UButton* MakeBarButton(UWidgetTree& Tree, const FText& Caption)
	{
		auto Bar = [](uint8 Red, uint8 Green, uint8 Blue)
		{
			FSlateBrush Brush;
			Brush.TintColor = FLinearColor::FromSRGBColor(FColor(Red, Green, Blue)).CopyWithNewOpacity(64.0f / 255.0f);
			return Brush;
		};
		UButton* Button = Tree.ConstructWidget<UButton>();
		Button->IsFocusable = false;
		FButtonStyle Style = Button->GetStyle();
		Style.SetNormal(Bar(0x99, 0x99, 0x99)).SetHovered(Bar(0xDD, 0xDD, 0xFF)).SetPressed(Bar(0xAA, 0xAA, 0xCC));
		Style.SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0));
		Button->SetStyle(Style);
		UTextBlock* Text = FMT2UIStyle::Label(Tree, Caption);
		Text->SetColorAndOpacity(FLinearColor::White);
		Button->AddChild(Text);
		FMT2UIStyle::PlaceCaption(Text, 26.0f);
		return Button;
	}

	// The bars are 26 pixels high and 32 apart.
	void AddBar(UWidgetTree& Tree, UVerticalBox* Box, UButton* Bar, float Width)
	{
		USizeBox* Size = Tree.ConstructWidget<USizeBox>();
		Size->SetMinDesiredWidth(Width);
		Size->SetHeightOverride(26.0f);
		Size->AddChild(Bar);
		UVerticalBoxSlot* Slot = Box->AddChildToVerticalBox(Size);
		Slot->SetHorizontalAlignment(HAlign_Center);
		Slot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 6.0f));
	}
}

TSharedRef<SWidget> UMT2QuestDialogWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("DialogRoot"));
		WidgetTree->RootWidget = Root;

		// uiscript/questdialog.py: a thin board in the middle of the screen, 20 pixels around the text.
		UOverlay* Board = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("DialogBoard"));
		UCanvasPanelSlot* BoardSlot = FMT2UIStyle::Place(Root, Board, FVector2D::ZeroVector, FVector2D::ZeroVector, FAnchors(0.5f), FVector2D(0.5));
		BoardSlot->SetAutoSize(true);
		UOverlaySlot* BackSlot = Board->AddChildToOverlay(WidgetTree->ConstructWidget<UMT2ThinBoard>());
		BackSlot->SetHorizontalAlignment(HAlign_Fill);
		BackSlot->SetVerticalAlignment(VAlign_Fill);

		// The board auto-sizes to its content, so a size box between the two provides the floor without
		// capping how large a long dialog may grow.
		BoardSizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("DialogSizeBox"));
		Board->AddChildToOverlay(BoardSizeBox);

		UVerticalBox* Content = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("DialogContent"));
		BoardSizeBox->AddChild(Content);
		if (USizeBoxSlot* ContentSlot = Cast<USizeBoxSlot>(Content->Slot))
		{
			ContentSlot->SetPadding(FMargin(20.0f, 21.0f, 20.0f, 20.0f));
		}
		ApplyMinimumSize();

		TitleText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("DialogTitle"));
		TitleText->SetFont(FMT2UIStyle::Font());
		TitleText->SetLineHeightPercentage(DialogLineHeight / FMT2UIStyle::LineHeight());
		TitleText->SetColorAndOpacity(FSlateColor(DialogTitleColor));
		Content->AddChildToVerticalBox(TitleText);

		BodyText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("DialogBody"));
		BodyText->SetFont(FMT2UIStyle::Font());
		BodyText->SetColorAndOpacity(FSlateColor(DialogBodyColor));
		BodyText->SetWrapTextAt(310.0f);
		BodyText->SetLineHeightPercentage(DialogLineHeight / FMT2UIStyle::LineHeight());
		if (UVerticalBoxSlot* BodySlot = Content->AddChildToVerticalBox(BodyText))
		{
			BodySlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 4.0f));
		}

		OptionsBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("DialogOptions"));
		Content->AddChildToVerticalBox(OptionsBox);

		InputBox = WidgetTree->ConstructWidget<UEditableTextBox>(
			UEditableTextBox::StaticClass(), TEXT("DialogInput"));
		InputBox->OnTextCommitted.AddUniqueDynamic(this, &UMT2QuestDialogWidget::HandleInputCommitted);
		InputBox->SetVisibility(ESlateVisibility::Collapsed);
		FEditableTextBoxStyle InputStyle = InputBox->GetWidgetStyle();
		FSlateBrush InputBack;
		InputBack.TintColor = FLinearColor(0.0f, 0.0f, 0.0f, 0.5f);
		InputStyle.SetBackgroundImageNormal(InputBack).SetBackgroundImageHovered(InputBack).SetBackgroundImageFocused(InputBack);
		InputStyle.SetFont(FMT2UIStyle::Font()).SetPadding(FMargin(3.0f, 3.0f));
		InputStyle.SetForegroundColor(FLinearColor::White).SetFocusedForegroundColor(FLinearColor::White);
		InputBox->SetWidgetStyle(InputStyle);
		USizeBox* InputSize = WidgetTree->ConstructWidget<USizeBox>();
		InputSize->SetWidthOverride(200.0f);
		InputSize->SetHeightOverride(18.0f);
		InputSize->AddChild(InputBox);
		UVerticalBoxSlot* InputSlot = Content->AddChildToVerticalBox(InputSize);
		InputSlot->SetHorizontalAlignment(HAlign_Center);
		InputSlot->SetPadding(FMargin(0.0f, 4.0f, 0.0f, 8.0f));

		InputConfirmButton = MakeBarButton(*WidgetTree, FText::FromString(TEXT("OK")));
		InputConfirmButton->OnClicked.AddUniqueDynamic(this, &UMT2QuestDialogWidget::HandleInputConfirmed);
		InputConfirmButton->SetVisibility(ESlateVisibility::Collapsed);
		ApplyWidgetSound(InputConfirmButton);
		AddBar(*WidgetTree, Content, InputConfirmButton, 100.0f);

		SetVisibility(ESlateVisibility::Collapsed);
		SetIsFocusable(true);
	}
	return Super::RebuildWidget();
}

void UMT2QuestDialogWidget::ApplyMinimumSize()
{
	if (!BoardSizeBox)
	{
		return;
	}
	// A minimum of 0 means "no floor", which the size box expresses by clearing the override.
	if (MinimumWidth > 0.0f) { BoardSizeBox->SetMinDesiredWidth(MinimumWidth); }
	else { BoardSizeBox->ClearMinDesiredWidth(); }

	if (MinimumHeight > 0.0f) { BoardSizeBox->SetMinDesiredHeight(MinimumHeight); }
	else { BoardSizeBox->ClearMinDesiredHeight(); }
}

void UMT2QuestDialogWidget::ShowDialog(const FMT2DialogPayload& Payload)
{
	TakeWidget();
	if (!OptionsBox)
	{
		return;
	}
	// Picks up a minimum changed after the tree was built (Blueprint default or runtime).
	ApplyMinimumSize();

	TitleText->SetText(FText::FromString(Payload.Title));
	TitleText->SetVisibility(Payload.Title.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	BodyText->SetText(FText::FromString(FString::Join(Payload.TextLines, TEXT("\n"))));

	OptionsBox->ClearChildren();
	OptionButtons.Reset();
	bNumericInputActive = Payload.bNumericInput;
	if (InputBox)
	{
		InputBox->SetText(FText::GetEmpty());
		InputBox->SetVisibility(Payload.bRequestsTextInput
			? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (InputConfirmButton)
	{
		InputConfirmButton->SetVisibility(Payload.bRequestsTextInput
			? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}

	TArray<FString> Options = Payload.Options;
	const float OptionWidth = Options.IsEmpty() ? 100.0f : 200.0f;
	if (Options.IsEmpty() && !Payload.bRequestsTextInput)
	{
		Options.Add(TEXT("OK"));
	}
	for (int32 Index = 0; Index < Options.Num(); ++Index)
	{
		UButton* OptionButton = MakeBarButton(*WidgetTree, FText::FromString(Options[Index]));
		OptionButton->OnClicked.AddUniqueDynamic(this, &UMT2QuestDialogWidget::HandleOptionClicked);

		// Option buttons are built per dialog, long after NativeConstruct walked the tree, and their
		// custom style carries no sound of its own.
		ApplyWidgetSound(OptionButton);
		AddBar(*WidgetTree, OptionsBox, OptionButton, OptionWidth);
		OptionButtons.Add(OptionButton);
	}

	SetVisibility(ESlateVisibility::Visible);
	if (Payload.bRequestsTextInput && InputBox)
	{
		InputBox->SetKeyboardFocus();
	}
}

void UMT2QuestDialogWidget::CloseDialog()
{
	SetVisibility(ESlateVisibility::Collapsed);
}

int32 UMT2QuestDialogWidget::FindClickedOption() const
{
	for (int32 Index = 0; Index < OptionButtons.Num(); ++Index)
	{
		if (OptionButtons[Index] && OptionButtons[Index]->IsHovered())
		{
			return Index + 1;
		}
	}
	return 0;
}

void UMT2QuestDialogWidget::HandleOptionClicked()
{
	const int32 Choice = FindClickedOption();
	CloseDialog();
	OnOptionSelected.Broadcast(Choice);
}

void UMT2QuestDialogWidget::HandleCloseClicked()
{
	CloseDialog();
	// Dismissal must not masquerade as submitting a legitimate empty input string.
	OnOptionSelected.Broadcast(0);
}

void UMT2QuestDialogWidget::HandleInputCommitted(const FText& Text, ETextCommit::Type CommitMethod)
{
	if (CommitMethod == ETextCommit::OnEnter)
	{
		HandleInputConfirmed();
	}
}

void UMT2QuestDialogWidget::HandleInputConfirmed()
{
	const FString Value = InputBox ? InputBox->GetText().ToString().TrimStartAndEnd() : FString();
	if (bNumericInputActive && !Value.IsNumeric())
	{
		return;
	}
	CloseDialog();
	OnTextSubmitted.Broadcast(Value);
}

FReply UMT2QuestDialogWidget::NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Escape && GetVisibility() == ESlateVisibility::Visible)
	{
		HandleCloseClicked();
		return FReply::Handled();
	}
	return Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
}
