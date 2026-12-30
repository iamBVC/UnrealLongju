/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "UI/MT2QuestLogWidget.h"

#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "Player/MT2PlayerState.h"
#include "Quests/MT2QuestManagerComponent.h"
#include "TimerManager.h"
#include "UI/MT2QuestLogEntryWidget.h"

void UMT2QuestLogWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (UMT2QuestManagerComponent* QuestManager = ResolveQuestManager())
	{
		BoundQuestManager = QuestManager;
		QuestManager->OnJournalChanged.AddUniqueDynamic(this, &UMT2QuestLogWidget::RefreshEntries);
	}
	// The PlayerState (and its replicated journal) may arrive after this widget is constructed, so poll
	// slowly as a fallback in addition to the change delegate.
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(RefreshTimer, this, &UMT2QuestLogWidget::RefreshEntries, 1.0f, true);
	}
	RefreshEntries();
}

void UMT2QuestLogWidget::NativeDestruct()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RefreshTimer);
	}
	if (BoundQuestManager.IsValid())
	{
		BoundQuestManager->OnJournalChanged.RemoveDynamic(this, &UMT2QuestLogWidget::RefreshEntries);
	}
	Super::NativeDestruct();
}

UMT2QuestManagerComponent* UMT2QuestLogWidget::ResolveQuestManager() const
{
	const APlayerController* Controller = GetOwningPlayer();
	AMT2PlayerState* State = Controller ? Controller->GetPlayerState<AMT2PlayerState>() : nullptr;
	return State ? State->GetQuestManagerComponent() : nullptr;
}

void UMT2QuestLogWidget::RefreshEntries()
{
	UMT2QuestManagerComponent* QuestManager = BoundQuestManager.Get();
	if (!QuestManager)
	{
		QuestManager = ResolveQuestManager();
		if (QuestManager)
		{
			BoundQuestManager = QuestManager;
			QuestManager->OnJournalChanged.AddUniqueDynamic(this, &UMT2QuestLogWidget::RefreshEntries);
		}
	}

	EntriesBox->ClearChildren();

	const TArray<FMT2QuestJournalEntry>& Entries =
		QuestManager ? QuestManager->GetJournalEntries() : TArray<FMT2QuestJournalEntry>();
	EmptyText->SetVisibility(Entries.IsEmpty() ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	for (const FMT2QuestJournalEntry& Entry : Entries)
	{
		// An entry with no title, summary or counter has nothing to tell the player. That happens when a
		// quest registered itself but its title lives in a script function the importer could not
		// convert; showing the script id ("dragon_lair_access") in its place is an identifier, not text.
		if (Entry.Title.IsEmpty() && Entry.Summary.IsEmpty() && Entry.Counter < 0)
		{
			continue;
		}

		UMT2QuestLogEntryWidget* Row = EntryClass ? CreateWidget<UMT2QuestLogEntryWidget>(GetOwningPlayer(), EntryClass) : nullptr;
		if (!Row)
		{
			continue;
		}
		Row->SetEntry(Entry.QuestId, Entry.Title, Entry.Summary, Entry.Counter);
		Row->OnQuestClicked.AddUniqueDynamic(this, &UMT2QuestLogWidget::HandleQuestClicked);
		EntriesBox->AddChild(Row);
	}
}

void UMT2QuestLogWidget::HandleQuestClicked(FName QuestId)
{
	if (UMT2QuestManagerComponent* QuestManager = ResolveQuestManager())
	{
		QuestManager->ServerOpenQuestDialog(QuestId);
	}
}
