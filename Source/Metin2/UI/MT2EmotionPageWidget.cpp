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
	// slot_cover_button_01/02.sub: the frame over a usable slot.
	const FMT2AtlasRegion CoverRegion(32.0f, 348.0f, 64.0f, 380.0f);
	const FMT2AtlasRegion CoverOverRegion(64.0f, 348.0f, 96.0f, 380.0f);
	constexpr int32 Columns = 6;
	constexpr int32 Rows = 3;
	constexpr float CellSize = 32.0f;
	constexpr float BarX = 12.0f;
	constexpr float BarWidth = 223.0f;
	constexpr float GridX = 30.0f;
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
			Cover = FMT2UIStyle::AtlasImage(*WidgetTree,
				FMT2UIStyle::LoadTexture(UMT2PathSettings::Path(TEXT("UI_PublicAtlas"))), CoverRegion);
			FMT2UIStyle::Place(Canvas, Cover, FVector2D::ZeroVector, Size);
			SetToolTipText(Definition->DisplayName);
		}
	}
	return Super::RebuildWidget();
}

void UMT2EmotionSlotWidget::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);
	SetCoverRegion(true);
}

void UMT2EmotionSlotWidget::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);
	SetCoverRegion(false);
}

void UMT2EmotionSlotWidget::SetCoverRegion(bool bOver)
{
	if (Cover)
	{
		Cover->SetBrush(FMT2UIStyle::AtlasBrush(FMT2UIStyle::LoadTexture(
			UMT2PathSettings::Path(TEXT("UI_PublicAtlas"))), bOver ? CoverOverRegion : CoverRegion));
	}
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
		BuildGrid(Canvas, NSLOCTEXT("MT2EmotionPage", "Alone", "Normal Emotion"), 11.0f, false);
		BuildGrid(Canvas, NSLOCTEXT("MT2EmotionPage", "WithPartner", "Mutual Emotion"), 158.0f, true);
	}
	return Super::RebuildWidget();
}

void UMT2EmotionPageWidget::BuildGrid(UCanvasPanel* Canvas, const FText& Title, float Top, bool bWithPartner)
{
	FMT2UIStyle::PlaceHorizontalBar(*WidgetTree, Canvas, FVector2D(BarX, Top), BarWidth);
	UTextBlock* Label = FMT2UIStyle::Label(*WidgetTree, Title, FMT2UIStyle::TextPixels, ETextJustify::Left);
	Label->SetColorAndOpacity(FMT2UIStyle::ScriptTextColor());
	FMT2UIStyle::Place(Canvas, Label, FVector2D(BarX + 3.0, Top + 3.0), FVector2D(200.0, 13.0));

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
