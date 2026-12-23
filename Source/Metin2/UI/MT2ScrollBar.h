/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "Styling/SlateBrush.h"
#include "MT2ScrollBar.generated.h"

class UScrollBox;

// ui.py ScrollBar: two arrow buttons and a grip. It moves the scroll box of the same window called ScrollBoxName.
UCLASS(meta = (DisplayName = "MT2 Scroll Bar"))
class METIN2_API UMT2ScrollBar : public UWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scroll Bar") FName ScrollBoxName;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scroll Bar") FSlateBrush UpBrush;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scroll Bar") FSlateBrush DownBrush;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scroll Bar") FSlateBrush GripBrush;
	// The line between the arrows; empty for the thin bars.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scroll Bar") FSlateBrush BaseBrush;
	// Pixels moved by an arrow.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scroll Bar") float Step = 20.0f;
	// Lists that hide the bar while everything fits.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scroll Bar") bool bHideWhenUseless = false;

	/** 0 at the top, 1 at the end. */
	float GetPosition() const;
	void SetPosition(float Position);
	void Move(float Pixels);
	bool IsUseless() const;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	UScrollBox* FindScrollBox() const;

	mutable TWeakObjectPtr<UScrollBox> ScrollBox;
};
