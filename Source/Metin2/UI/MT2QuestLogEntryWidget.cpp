/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "UI/MT2QuestLogEntryWidget.h"

#include "Components/Button.h"
#include "Components/TextBlock.h"

void UMT2QuestLogEntryWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	ClickButton->OnClicked.AddUniqueDynamic(this, &UMT2QuestLogEntryWidget::HandleClicked);
}

void UMT2QuestLogEntryWidget::SetEntry(FName InQuestId, const FText& Title, const FText& Summary, int32 Counter)
{
	QuestId = InQuestId;
	TitleText->SetText(Title);
	SummaryText->SetText(Summary);
	SummaryText->SetVisibility(Summary.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	// Counter is -1 when the quest shows no progress figure.
	CounterText->SetText(FText::FromString(FString::Printf(TEXT("Progress : %d"), Counter)));
	CounterText->SetVisibility(Counter >= 0 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}

void UMT2QuestLogEntryWidget::HandleClicked()
{
	OnQuestClicked.Broadcast(QuestId);
}
