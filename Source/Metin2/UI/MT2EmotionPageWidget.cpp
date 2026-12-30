/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/


#include "UI/MT2EmotionPageWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Characters/MT2PlayerCharacter.h"
#include "Components/Image.h"
#include "Emotions/MT2EmotionComponent.h"
#include "Engine/LocalPlayer.h"
#include "UI/MT2CursorCarrySubsystem.h"

void UMT2EmotionSlotWidget::NativePreConstruct()
{
	Super::NativePreConstruct();
	const FMT2EmotionDefinition* Definition = MT2Emotions::Find(Emotion);
	IconImage->SetVisibility(Definition ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	if (Definition) { IconImage->SetBrush(Definition->MakeIconBrush()); }
	SetToolTipText(Definition ? Definition->DisplayName : FText::GetEmpty());
	SetVisibility(ESlateVisibility::Visible);
	ShowCover(false);
}

void UMT2EmotionSlotWidget::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);
	ShowCover(true);
}

void UMT2EmotionSlotWidget::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);
	ShowCover(false);
}

void UMT2EmotionSlotWidget::ShowCover(bool bHovered)
{
	const bool bUsable = Emotion != EMT2Emotion::None;
	CoverImage->SetVisibility(bUsable && !bHovered ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	HoveredCoverImage->SetVisibility(bUsable && bHovered ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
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

void UMT2EmotionPageWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	WidgetTree->ForEachWidget([this](UWidget* Widget)
	{
		if (UMT2EmotionSlotWidget* EmotionSlot = Cast<UMT2EmotionSlotWidget>(Widget))
		{
			EmotionSlot->OnPickedUp.AddUObject(this, &UMT2EmotionPageWidget::HandlePickedUp);
			EmotionSlot->OnPerformed.AddUObject(this, &UMT2EmotionPageWidget::HandlePerformed);
			EmotionSlots.Add(EmotionSlot);
		}
	});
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
