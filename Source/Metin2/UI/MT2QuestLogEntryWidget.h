/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "UI/MT2UserWidget.h"
#include "CoreMinimal.h"
#include "MT2QuestLogEntryWidget.generated.h"

class UButton;
class UTextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMT2QuestEntryClickedSignature, FName, QuestId);

// One clickable row of the quest log: title, optional summary and progress counter. Clicking it opens that quest's dialog.
UCLASS(Abstract)
class METIN2_API UMT2QuestLogEntryWidget : public UMT2UserWidget
{
	GENERATED_BODY()

public:
	// Fills the row. Summary/Counter are optional (Counter < 0 hides the progress line).
	void SetEntry(FName InQuestId, const FText& Title, const FText& Summary, int32 Counter);

	UPROPERTY(BlueprintAssignable, Category = "Quest")
	FMT2QuestEntryClickedSignature OnQuestClicked;

protected:
	virtual void NativeOnInitialized() override;

private:
	UFUNCTION()
	void HandleClicked();

	UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> ClickButton;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UTextBlock> TitleText;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UTextBlock> SummaryText;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UTextBlock> CounterText;

	FName QuestId;
};
