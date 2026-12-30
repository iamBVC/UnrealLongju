/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "CoreMinimal.h"
#include "UI/MT2UserWidget.h"
#include "MT2QuestionWidget.generated.h"

class UButton;
class UEditableTextBox;
class UTextBlock;

// Question of a window: yes and no, a single OK, or a line of text to fill in. Its look is that of /Game/UI/MT2Question.
UCLASS(Abstract)
class METIN2_API UMT2QuestionWidget : public UMT2UserWidget
{
	GENERATED_BODY()

public:
	void Ask(const FText& Question, TFunction<void()> OnYes, TFunction<void()> OnNo = nullptr);
	// A message with a single button.
	void Tell(const FText& Message, TFunction<void()> OnClosed = nullptr);
	void AskText(const FText& Question, const FString& InitialText, TFunction<void(const FString&)> OnYes, TFunction<void()> OnNo = nullptr);
	void Dismiss();
	void Refuse();
	bool IsAsking() const { return GetVisibility() != ESlateVisibility::Collapsed; }

protected:
	virtual void NativeOnInitialized() override;

private:
	void Show(const FText& Text, bool bWithInput, bool bSingleAnswer, TFunction<void()> OnYes, TFunction<void()> OnNo);
	UFUNCTION() void HandleYes();
	UFUNCTION() void HandleNo() { Refuse(); }
	UFUNCTION() void HandleAnswerCommitted(const FText& Text, ETextCommit::Type CommitMethod);

	UPROPERTY(meta = (BindWidget)) TObjectPtr<UTextBlock> MessageText;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> YesButton;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> NoButton;
	// Takes the place of the other two under a plain message.
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> OkButton;
	// Shown instead of MessageText while a line has to be filled in.
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UWidget> InputPanel;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UTextBlock> InputMessageText;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UEditableTextBox> AnswerInput;

	TFunction<void()> PendingAnswer;
	TFunction<void()> PendingRefusal;
};
