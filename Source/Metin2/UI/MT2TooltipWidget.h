/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "Blueprint/UserWidget.h"
#include "CoreMinimal.h"
#include "MT2TooltipWidget.generated.h"

class UTextBlock;
class UVerticalBox;

// Tooltip made of text lines. The Blueprint owns the board, the look of a line and the colours.
UCLASS(Abstract)
class METIN2_API UMT2TooltipWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;

	void AddLine(const FString& Text, const FLinearColor& Color);
	// The gap between two groups of lines.
	void AddSpace();

	UPROPERTY(EditAnywhere, Category = "Tooltip")
	float SectionSpacing = 5.0f;

	UPROPERTY(meta = (BindWidget)) TObjectPtr<UVerticalBox> LinesBox;

private:
	// A line in LinesBox as an example: every line gets its font, wrapping, alignment and margins. Not a widget of its
	// own, because an open inventory holds hundreds of lines.
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UTextBlock> LineText;

	FMargin LinePadding;
	TEnumAsByte<EHorizontalAlignment> LineAlignment = HAlign_Center;
};
