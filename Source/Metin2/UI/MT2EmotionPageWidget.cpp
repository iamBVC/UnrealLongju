/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/


#include "UI/MT2EmotionPageWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Characters/MT2PlayerCharacter.h"
#include "Components/CanvasPanel.h"
#include "Config/MT2PathSettings.h"
#include "Emotions/MT2EmotionComponent.h"
#include "Engine/LocalPlayer.h"
#include "UI/MT2CursorCarrySubsystem.h"
#include "UI/MT2UIStyle.h"

namespace
{
	const FMT2AtlasRegion SlotBaseRegion(0.0f, 348.0f, 32.0f, 380.0f);
	constexpr int32 Columns = 6;
	constexpr int32 Rows = 3;
	constexpr float CellSize = 32.0f;
	constexpr float BarX = 7.0f;
	constexpr float BarWidth = 223.0f;
	constexpr float GridX = 22.0f;
	constexpr float GridOffsetY = 22.0f;
}

TSharedRef<SWidget> UMT2EmotionSlotWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
		WidgetTree->RootWidget = Canvas;
		const FVector2D Size(CellSize, CellSize);
		FMT2UIStyle::Place(Canvas, FMT2UIStyle::AtlasImage(*WidgetTree,
			FMT2UIStyle::LoadTexture(UMT2PathSettings::Path(TEXT("UI_PublicAtlas"))), SlotBaseRegion), FVector2D::ZeroVector, Size);
		if (const FMT2EmotionDefinition* Definition = MT2Emotions::Find(Emotion))
		{
			UImage* Icon = WidgetTree->ConstructWidget<UImage>();
			Icon->SetBrush(Definition->MakeIconBrush());
			FMT2UIStyle::Place(Canvas, Icon, FVector2D::ZeroVector, Size);
			SetToolTipText(Definition->DisplayName);
		}
	}
	return Super::RebuildWidget();
}

FReply UMT2EmotionSlotWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (Emotion != EMT2Emotion::None && InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		OnPickedUp.Broadcast(Emotion);
		return FReply::Handled();
	}
	if (Emotion != EMT2Emotion::None && InMouseEvent.GetEffectingButton() == EKeys::RightMouseButton)
	{
		OnPerformed.Broadcast(Emotion);
		return FReply::Handled();
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

TSharedRef<SWidget> UMT2EmotionPageWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
		WidgetTree->RootWidget = Canvas;
		BuildGrid(Canvas, NSLOCTEXT("MT2EmotionPage", "Alone", "Normal Emotion"), 5.0f, false);
		BuildGrid(Canvas, NSLOCTEXT("MT2EmotionPage", "WithPartner", "Mutual Emotion"), 152.0f, true);
	}
	return Super::RebuildWidget();
}

void UMT2EmotionPageWidget::BuildGrid(UCanvasPanel* Canvas, const FText& Title, float Top, bool bWithPartner)
{
	FMT2UIStyle::PlaceHorizontalBar(*WidgetTree, Canvas, FVector2D(BarX, Top), BarWidth);
	UTextBlock* Label = FMT2UIStyle::Label(*WidgetTree, Title, 10, ETextJustify::Left);
	Label->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.89f, 0.678f)));
	FMT2UIStyle::Place(Canvas, Label, FVector2D(BarX + 7.0, Top + 2.0), FVector2D(200.0, 13.0));

	const TArray<FMT2EmotionDefinition> Emotions = MT2Emotions::GetAll().FilterByPredicate(
		[bWithPartner](const FMT2EmotionDefinition& Entry) { return Entry.HasPartner() == bWithPartner; });
	for (int32 Index = 0; Index < Columns * Rows; ++Index)
	{
		UMT2EmotionSlotWidget* Cell = CreateWidget<UMT2EmotionSlotWidget>(GetOwningPlayer(), UMT2EmotionSlotWidget::StaticClass());
		if (Emotions.IsValidIndex(Index)) { Cell->SetEmotion(Emotions[Index].Id); }
		Cell->OnPickedUp.AddUObject(this, &UMT2EmotionPageWidget::HandlePickedUp);
		Cell->OnPerformed.AddUObject(this, &UMT2EmotionPageWidget::HandlePerformed);
		FMT2UIStyle::Place(Canvas, Cell, FVector2D(GridX + (Index % Columns) * CellSize,
			Top + GridOffsetY + (Index / Columns) * CellSize), FVector2D(CellSize, CellSize));
		EmotionSlots.Add(Cell);
	}
}

void UMT2EmotionPageWidget::HandlePickedUp(EMT2Emotion Emotion)
{
	UMT2CursorCarrySubsystem* Carry = GetOwningLocalPlayer()
		? GetOwningLocalPlayer()->GetSubsystem<UMT2CursorCarrySubsystem>() : nullptr;
	const FMT2EmotionDefinition* Definition = MT2Emotions::Find(Emotion);
	if (!Carry || !Definition)
	{
		return;
	}
	if (Carry->IsCarrying())
	{
		Carry->CancelCarry();
		return;
	}
	Carry->BeginCarry(EMT2CarryKind::Emotion, static_cast<int32>(Emotion), INDEX_NONE, Definition->MakeIconBrush());
}

void UMT2EmotionPageWidget::HandlePerformed(EMT2Emotion Emotion)
{
	if (const AMT2PlayerCharacter* Character = Cast<AMT2PlayerCharacter>(GetOwningPlayerPawn()))
	{
		Character->GetEmotionComponent()->RequestEmotion(Emotion);
	}
}
