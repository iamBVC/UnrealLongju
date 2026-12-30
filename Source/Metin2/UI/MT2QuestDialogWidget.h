/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "CoreMinimal.h"
#include "Types/SlateEnums.h"
#include "Quests/MT2QuestTypes.h"
#include "UI/MT2UserWidget.h"
#include "MT2QuestDialogWidget.generated.h"

class UButton;
class UEditableTextBox;
class UMT2QuestDialogOptionWidget;
class UPanelWidget;
class UTextBlock;
class UWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMT2DialogOptionSignature, int32, ChoiceIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMT2DialogTextSignature, const FString&, Text);

// The old quest conversation window (uiQuest): board, title line, say() text, select() option
// buttons. The quest component feeds it dialog payloads and receives the answer.
UCLASS(Abstract)
class METIN2_API UMT2QuestDialogWidget : public UMT2UserWidget
{
	GENERATED_BODY()

public:
	void ShowDialog(const FMT2DialogPayload& Payload);
	void CloseDialog();

	// 1-based option index; 0 = dismissed (Escape / close).
	UPROPERTY(BlueprintAssignable, Category = "Quest")
	FMT2DialogOptionSignature OnOptionSelected;

	UPROPERTY(BlueprintAssignable, Category = "Quest")
	FMT2DialogTextSignature OnTextSubmitted;

protected:
	virtual void NativeOnInitialized() override;
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

private:
	void Choose(int32 Choice);
	void SubmitText();
	UFUNCTION() void HandleOkClicked();
	UFUNCTION() void HandleInputCommitted(const FText& Text, ETextCommit::Type CommitMethod);

	UPROPERTY(EditAnywhere, Category = "Quest Dialog")
	TSubclassOf<UMT2QuestDialogOptionWidget> OptionClass;

	UPROPERTY(meta = (BindWidget)) TObjectPtr<UTextBlock> TitleText;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UTextBlock> BodyText;
	// One OptionClass for each answer.
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UPanelWidget> OptionsBox;
	// Everything that belongs to the line of text a quest can ask for.
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UWidget> InputPanel;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UEditableTextBox> InputBox;
	// Under a page without answers, and under the line of text.
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> OkButton;

	bool bTextInputActive = false;
	bool bNumericInputActive = false;
};
