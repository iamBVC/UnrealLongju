/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "UI/MT2ChatBackdrop.h"

#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SLeafWidget.h"

class SMT2ChatBackdrop : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SMT2ChatBackdrop) {}
	SLATE_END_ARGS()

	void Construct(const FArguments&) {}

	void SetWriting(bool bInWriting)
	{
		bWriting = bInWriting;
		Invalidate(EInvalidateWidgetReason::Paint);
	}

	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }

	virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
		FSlateWindowElementList& Elements, int32 LayerId, const FWidgetStyle& Style, bool) const override
	{
		const FLinearColor Tint = Style.GetColorAndOpacityTint();
		if (bWriting)
		{
			FSlateDrawElement::MakeBox(Elements, LayerId, Geometry.ToPaintGeometry(), FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")),
				ESlateDrawEffect::None, FLinearColor(0.0f, 0.0f, 0.0f, 0.5f * Tint.A));
		}
		else
		{
			const TArray<FSlateGradientStop> Stops = {
				FSlateGradientStop(FVector2D::ZeroVector, FLinearColor::Transparent),
				FSlateGradientStop(FVector2D(Geometry.GetLocalSize()), FLinearColor(0.0f, 0.0f, 0.0f, 0.8f * Tint.A))};
			// Stops on a vertical line are given as a horizontal gradient.
			FSlateDrawElement::MakeGradient(Elements, LayerId, Geometry.ToPaintGeometry(), Stops, Orient_Horizontal);
		}
		return LayerId;
	}

private:
	bool bWriting = false;
};

TSharedRef<SWidget> UMT2ChatBackdrop::RebuildWidget()
{
	Backdrop = SNew(SMT2ChatBackdrop);
	Backdrop->SetWriting(bWriting);
	return Backdrop.ToSharedRef();
}

void UMT2ChatBackdrop::SetWriting(bool bInWriting)
{
	bWriting = bInWriting;
	if (Backdrop)
	{
		Backdrop->SetWriting(bWriting);
	}
}

void UMT2ChatBackdrop::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	Backdrop.Reset();
}
