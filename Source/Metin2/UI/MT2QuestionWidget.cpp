/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "UI/MT2QuestionWidget.h"

#include "Components/Button.h"
#include "Components/EditableTextBox.h"
#include "Components/TextBlock.h"

namespace
{
	void SetShown(UWidget* Widget, bool bShown)
	{
		Widget->SetVisibility(bShown ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
}

void UMT2QuestionWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	YesButton->OnClicked.AddUniqueDynamic(this, &UMT2QuestionWidget::HandleYes);
	OkButton->OnClicked.AddUniqueDynamic(this, &UMT2QuestionWidget::HandleYes);
	NoButton->OnClicked.AddUniqueDynamic(this, &UMT2QuestionWidget::HandleNo);
	AnswerInput->OnTextCommitted.AddUniqueDynamic(this, &UMT2QuestionWidget::HandleAnswerCommitted);
	Dismiss();
}

void UMT2QuestionWidget::Show(const FText& Text, bool bWithInput, bool bSingleAnswer, TFunction<void()> OnYes, TFunction<void()> OnNo)
{
	PendingAnswer = MoveTemp(OnYes);
	PendingRefusal = MoveTemp(OnNo);
	(bWithInput ? InputMessageText : MessageText)->SetText(Text);
	SetShown(MessageText, !bWithInput);
	SetShown(InputPanel, bWithInput);
	SetShown(YesButton, !bSingleAnswer);
	SetShown(NoButton, !bSingleAnswer);
	SetShown(OkButton, bSingleAnswer);
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);
}

void UMT2QuestionWidget::Ask(const FText& Question, TFunction<void()> OnYes, TFunction<void()> OnNo)
{
	Show(Question, false, false, MoveTemp(OnYes), MoveTemp(OnNo));
}

void UMT2QuestionWidget::Tell(const FText& Message, TFunction<void()> OnClosed)
{
	Show(Message, false, true, OnClosed, OnClosed);
}

void UMT2QuestionWidget::AskText(const FText& Question, const FString& InitialText, TFunction<void(const FString&)> OnYes, TFunction<void()> OnNo)
{
	Show(Question, true, false, [this, OnYes = MoveTemp(OnYes)] { OnYes(AnswerInput->GetText().ToString()); }, MoveTemp(OnNo));
	AnswerInput->SetText(FText::FromString(InitialText));
	AnswerInput->SetKeyboardFocus();
}

void UMT2QuestionWidget::Dismiss()
{
	PendingAnswer = nullptr;
	PendingRefusal = nullptr;
	SetVisibility(ESlateVisibility::Collapsed);
}

void UMT2QuestionWidget::Refuse()
{
	const TFunction<void()> Refusal = MoveTemp(PendingRefusal);
	Dismiss();
	if (Refusal) { Refusal(); }
}

void UMT2QuestionWidget::HandleYes()
{
	const TFunction<void()> Answer = MoveTemp(PendingAnswer);
	Dismiss();
	if (Answer) { Answer(); }
}

void UMT2QuestionWidget::HandleAnswerCommitted(const FText& Text, ETextCommit::Type CommitMethod)
{
	if (CommitMethod == ETextCommit::OnEnter) { HandleYes(); }
}
