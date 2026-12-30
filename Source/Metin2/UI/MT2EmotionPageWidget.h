/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/


#pragma once

#include "CoreMinimal.h"
#include "Emotions/MT2EmotionTypes.h"
#include "UI/MT2UserWidget.h"
#include "MT2EmotionPageWidget.generated.h"

class UImage;

DECLARE_MULTICAST_DELEGATE_OneParam(FMT2EmotionSlotSignature, EMT2Emotion);

// One 32x32 cell: a left click picks the emotion up for the quick slots, a right click performs it.
UCLASS(Abstract)
class METIN2_API UMT2EmotionSlotWidget : public UMT2UserWidget
{
	GENERATED_BODY()

public:
	EMT2Emotion GetEmotion() const { return Emotion; }

	FMT2EmotionSlotSignature OnPickedUp;
	FMT2EmotionSlotSignature OnPerformed;

protected:
	virtual void NativePreConstruct() override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;

private:
	void ShowCover(bool bHovered);

	// Chosen for every slot in the Blueprint of the page. None leaves the slot empty.
	UPROPERTY(EditAnywhere, Category = "Emotion") EMT2Emotion Emotion = EMT2Emotion::None;

	UPROPERTY(meta = (BindWidget)) TObjectPtr<UImage> IconImage;
	// Frame over a usable slot, and the one under the mouse.
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UImage> CoverImage;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UImage> HoveredCoverImage;
};

// The character window's emotion page. Its Blueprint may hold any number of emotion slots, in any place.
UCLASS(Abstract)
class METIN2_API UMT2EmotionPageWidget : public UMT2UserWidget
{
	GENERATED_BODY()

public:
	const TArray<TObjectPtr<UMT2EmotionSlotWidget>>& GetSlots() const { return EmotionSlots; }

protected:
	virtual void NativeOnInitialized() override;

private:
	void HandlePickedUp(EMT2Emotion Emotion);
	void HandlePerformed(EMT2Emotion Emotion);

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMT2EmotionSlotWidget>> EmotionSlots;
};
