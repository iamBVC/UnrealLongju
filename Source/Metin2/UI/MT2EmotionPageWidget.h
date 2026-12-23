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
class UCanvasPanel;

DECLARE_MULTICAST_DELEGATE_OneParam(FMT2EmotionSlotSignature, EMT2Emotion);

// One 32x32 cell: a left click picks the emotion up for the quick slots, a right click performs it.
UCLASS()
class METIN2_API UMT2EmotionSlotWidget : public UMT2UserWidget
{
	GENERATED_BODY()

public:
	void SetEmotion(EMT2Emotion InEmotion) { Emotion = InEmotion; }
	EMT2Emotion GetEmotion() const { return Emotion; }

	FMT2EmotionSlotSignature OnPickedUp;
	FMT2EmotionSlotSignature OnPerformed;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;

private:
	void SetCoverRegion(bool bOver);

	UPROPERTY(Transient) TObjectPtr<UImage> Cover;
	EMT2Emotion Emotion = EMT2Emotion::None;
};

// The character window's emotion page, after uiscript/characterwindow.py Emoticon_Page: a 6x3 grid
// for the player alone and one for the emotions with a partner.
UCLASS()
class METIN2_API UMT2EmotionPageWidget : public UMT2UserWidget
{
	GENERATED_BODY()

public:
	const TArray<TObjectPtr<UMT2EmotionSlotWidget>>& GetSlots() const { return EmotionSlots; }

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	void BuildGrid(UCanvasPanel* Canvas, const FText& Title, float Top, bool bWithPartner);
	void HandlePickedUp(EMT2Emotion Emotion);
	void HandlePerformed(EMT2Emotion Emotion);

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMT2EmotionSlotWidget>> EmotionSlots;
};
