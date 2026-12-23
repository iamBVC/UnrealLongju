/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "UI/MT2QuestLogEntryWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Config/MT2PathSettings.h"
#include "UI/MT2UIStyle.h"

namespace
{
	UTextBlock* MakeLine(UWidgetTree& Tree, UVerticalBox& Parent)
	{
		UTextBlock* Text = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Text->SetFont(FMT2UIStyle::Font());
		Text->SetColorAndOpacity(FMT2UIStyle::ScriptTextColor());
		Text->SetAutoWrapText(true);
		if (UVerticalBoxSlot* BoxSlot = Parent.AddChildToVerticalBox(Text))
		{
			// The lines of the old page are 16 pixels apart.
			BoxSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 4.0f));
			FSlateChildSize Size;
			Size.SizeRule = ESlateSizeRule::Automatic;
			BoxSlot->SetSize(Size);
			BoxSlot->SetHorizontalAlignment(HAlign_Fill);
		}
		return Text;
	}
}

TSharedRef<SWidget> UMT2QuestLogEntryWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		// The whole row is the button, so clicking anywhere on the entry opens the quest.
		ClickButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("ClickButton"));
		// Transparent styling: the row should read as text, not as a chunky button.
		FButtonStyle Style = ClickButton->GetStyle();
		Style.Normal.TintColor = FSlateColor(FLinearColor(1.0f, 1.0f, 1.0f, 0.0f));
		Style.Hovered.TintColor = FSlateColor(FLinearColor(1.0f, 1.0f, 1.0f, 0.10f));
		Style.Pressed.TintColor = FSlateColor(FLinearColor(1.0f, 1.0f, 1.0f, 0.18f));
		Style.SetNormalPadding(FMargin(0.0f)).SetPressedPadding(FMargin(0.0f));
		ClickButton->SetStyle(Style);
		ClickButton->OnClicked.AddUniqueDynamic(this, &UMT2QuestLogEntryWidget::HandleClicked);

		Lines = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Lines"));
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
		UOverlay* Icon = WidgetTree->ConstructWidget<UOverlay>();
		// quest/slot_base.sub with the letter of the running quests on it.
		Icon->AddChildToOverlay(FMT2UIStyle::AtlasImage(*WidgetTree,
			FMT2UIStyle::LoadTexture(UMT2PathSettings::Path(TEXT("UI_QuestAtlas"))), FMT2AtlasRegion(0.0f, 96.0f, 32.0f, 128.0f)));
		if (UTexture2D* Letter = FMT2UIStyle::LoadTexture(UMT2PathSettings::Path(TEXT("ymir_work_icon_item_T_scroll_open"))))
		{
			Icon->AddChildToOverlay(FMT2UIStyle::Image(*WidgetTree, Letter));
		}
		if (UHorizontalBoxSlot* IconSlot = Row->AddChildToHorizontalBox(Icon))
		{
			IconSlot->SetPadding(FMargin(0.0f, 6.0f, 10.0f, 22.0f));
			IconSlot->SetVerticalAlignment(VAlign_Top);
		}
		if (UHorizontalBoxSlot* LinesSlot = Row->AddChildToHorizontalBox(Lines))
		{
			LinesSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		}
		if (UButtonSlot* ButtonSlot = Cast<UButtonSlot>(ClickButton->AddChild(Row)))
		{
			ButtonSlot->SetPadding(FMargin(0.0f));
			ButtonSlot->SetHorizontalAlignment(HAlign_Fill);
		}

		TitleText = MakeLine(*WidgetTree, *Lines);
		SummaryText = MakeLine(*WidgetTree, *Lines);
		CounterText = MakeLine(*WidgetTree, *Lines);

		WidgetTree->RootWidget = ClickButton;
		ApplyEntry();
	}
	return Super::RebuildWidget();
}

void UMT2QuestLogEntryWidget::SetEntry(
	FName InQuestId, const FText& Title, const FText& Summary, int32 Counter)
{
	QuestId = InQuestId;
	PendingTitle = Title;
	PendingSummary = Summary;
	PendingCounter = Counter;
	ApplyEntry();
}

void UMT2QuestLogEntryWidget::ApplyEntry()
{
	const FText& Title = PendingTitle;
	const FText& Summary = PendingSummary;
	const int32 Counter = PendingCounter;
	if (TitleText)
	{
		TitleText->SetText(Title);
	}
	if (SummaryText)
	{
		SummaryText->SetText(Summary);
		SummaryText->SetVisibility(
			Summary.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
	if (CounterText)
	{
		// Counter is -1 when the quest shows no progress figure.
		CounterText->SetText(FText::FromString(FString::Printf(TEXT("Progress : %d"), Counter)));
		CounterText->SetVisibility(
			Counter >= 0 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void UMT2QuestLogEntryWidget::HandleClicked()
{
	OnQuestClicked.Broadcast(QuestId);
}
