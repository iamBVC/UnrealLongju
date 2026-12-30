/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "UI/MT2QuestDialogWidget.h"

#include "Components/Button.h"
#include "Components/EditableTextBox.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "InputCoreTypes.h"
#include "UI/MT2QuestDialogOptionWidget.h"

void UMT2QuestDialogWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	OkButton->OnClicked.AddUniqueDynamic(this, &UMT2QuestDialogWidget::HandleOkClicked);
	InputBox->OnTextCommitted.AddUniqueDynamic(this, &UMT2QuestDialogWidget::HandleInputCommitted);
	SetIsFocusable(true);
	SetVisibility(ESlateVisibility::Collapsed);
}

void UMT2QuestDialogWidget::ShowDialog(const FMT2DialogPayload& Payload)
{
	TitleText->SetText(FText::FromString(Payload.Title));
	TitleText->SetVisibility(Payload.Title.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	BodyText->SetText(FText::FromString(FString::Join(Payload.TextLines, TEXT("\n"))));

	bTextInputActive = Payload.bRequestsTextInput;
	bNumericInputActive = Payload.bNumericInput;
	InputBox->SetText(FText::GetEmpty());
	InputPanel->SetVisibility(bTextInputActive ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	OkButton->SetVisibility(bTextInputActive || Payload.Options.IsEmpty() ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);

	OptionsBox->ClearChildren();
	for (int32 Index = 0; Index < Payload.Options.Num(); ++Index)
	{
		if (UMT2QuestDialogOptionWidget* Option = OptionClass ? CreateWidget<UMT2QuestDialogOptionWidget>(this, OptionClass) : nullptr)
		{
			Option->SetOption(FText::FromString(Payload.Options[Index]), [this, Index] { Choose(Index + 1); });
			OptionsBox->AddChild(Option);
		}
	}

	SetVisibility(ESlateVisibility::Visible);
	if (bTextInputActive)
	{
		InputBox->SetKeyboardFocus();
	}
}

void UMT2QuestDialogWidget::CloseDialog()
{
	SetVisibility(ESlateVisibility::Collapsed);
}

void UMT2QuestDialogWidget::Choose(int32 Choice)
{
	CloseDialog();
	OnOptionSelected.Broadcast(Choice);
}

void UMT2QuestDialogWidget::HandleOkClicked()
{
	if (bTextInputActive) { SubmitText(); }
	else { Choose(1); }
}

void UMT2QuestDialogWidget::HandleInputCommitted(const FText& Text, ETextCommit::Type CommitMethod)
{
	if (CommitMethod == ETextCommit::OnEnter)
	{
		SubmitText();
	}
}

void UMT2QuestDialogWidget::SubmitText()
{
	const FString Value = InputBox->GetText().ToString().TrimStartAndEnd();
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
		// Dismissal must not masquerade as submitting a legitimate empty input string.
		Choose(0);
		return FReply::Handled();
	}
	return Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
}
