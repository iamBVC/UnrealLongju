/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "UI/MT2ScrollBar.h"

#include "Blueprint/WidgetTree.h"
#include "Components/ScrollBox.h"
#include "Input/Events.h"
#include "InputCoreTypes.h"
#include "Rendering/DrawElements.h"
#include "Widgets/SLeafWidget.h"

class SMT2ScrollBar : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SMT2ScrollBar) {}
		SLATE_ARGUMENT(UMT2ScrollBar*, Owner)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args)
	{
		Owner = Args._Owner;
		// The content can change without telling the bar.
		SetCanTick(false);
		ForceVolatile(true);
	}

	virtual FVector2D ComputeDesiredSize(float) const override
	{
		return Owner.IsValid() ? FVector2D(Owner->UpBrush.ImageSize) : FVector2D::ZeroVector;
	}

	virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
		FSlateWindowElementList& Elements, int32 LayerId, const FWidgetStyle& Style, bool) const override
	{
		if (!Owner.IsValid() || (Owner->bHideWhenUseless && Owner->IsUseless()))
		{
			return LayerId;
		}
		const FVector2f Size = Geometry.GetLocalSize();
		auto Draw = [&](const FSlateBrush& Brush, float Top, float Height)
		{
			if (Brush.GetResourceObject() && Height > 0.0f)
			{
				const float Width = FMath::Min<float>(Size.X, Brush.ImageSize.X);
				FSlateDrawElement::MakeBox(Elements, LayerId, Geometry.ToPaintGeometry(FVector2f(Width, Height),
					FSlateLayoutTransform(FVector2f(FMath::RoundToFloat((Size.X - Width) * 0.5f), Top))), &Brush,
					ESlateDrawEffect::None, Style.GetColorAndOpacityTint());
			}
		};
		const float Up = Owner->UpBrush.ImageSize.Y;
		const float Down = Owner->DownBrush.ImageSize.Y;
		Draw(Owner->BaseBrush, Up, Size.Y - Up - Down);
		Draw(Owner->UpBrush, 0.0f, Up);
		Draw(Owner->DownBrush, Size.Y - Down, Down);
		Draw(Owner->GripBrush, FMath::RoundToFloat(Up + Owner->GetPosition() * Track(Size.Y)), Owner->GripBrush.ImageSize.Y);
		return LayerId;
	}

	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override
	{
		if (Event.GetEffectingButton() != EKeys::LeftMouseButton || !Owner.IsValid())
		{
			return FReply::Unhandled();
		}
		const float Y = Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition()).Y;
		const float Height = Geometry.GetLocalSize().Y;
		if (Y < Owner->UpBrush.ImageSize.Y)
		{
			Owner->Move(-Owner->Step);
			return FReply::Handled();
		}
		if (Y >= Height - Owner->DownBrush.ImageSize.Y)
		{
			Owner->Move(Owner->Step);
			return FReply::Handled();
		}
		DragTo(Y, Height);
		return FReply::Handled().CaptureMouse(SharedThis(this));
	}

	virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override
	{
		if (!HasMouseCapture())
		{
			return FReply::Unhandled();
		}
		DragTo(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition()).Y, Geometry.GetLocalSize().Y);
		return FReply::Handled();
	}

	virtual FReply OnMouseButtonUp(const FGeometry&, const FPointerEvent&) override
	{
		return HasMouseCapture() ? FReply::Handled().ReleaseMouseCapture() : FReply::Unhandled();
	}

private:
	float Track(float Height) const
	{
		return FMath::Max(0.0f, Height - Owner->UpBrush.ImageSize.Y - Owner->DownBrush.ImageSize.Y - Owner->GripBrush.ImageSize.Y);
	}

	void DragTo(float Y, float Height)
	{
		if (const float Length = Owner.IsValid() ? Track(Height) : 0.0f; Length > 0.0f)
		{
			Owner->SetPosition((Y - Owner->UpBrush.ImageSize.Y - Owner->GripBrush.ImageSize.Y * 0.5f) / Length);
		}
	}

	TWeakObjectPtr<UMT2ScrollBar> Owner;
};

TSharedRef<SWidget> UMT2ScrollBar::RebuildWidget()
{
	return SNew(SMT2ScrollBar).Owner(this);
}

UScrollBox* UMT2ScrollBar::FindScrollBox() const
{
	if (!ScrollBox.IsValid())
	{
		if (const UWidgetTree* Tree = GetTypedOuter<UWidgetTree>())
		{
			ScrollBox = Cast<UScrollBox>(Tree->FindWidget(ScrollBoxName));
		}
	}
	return ScrollBox.Get();
}

float UMT2ScrollBar::GetPosition() const
{
	const UScrollBox* Box = FindScrollBox();
	const float End = Box ? Box->GetScrollOffsetOfEnd() : 0.0f;
	return End > 0.0f ? FMath::Clamp(Box->GetScrollOffset() / End, 0.0f, 1.0f) : 0.0f;
}

void UMT2ScrollBar::SetPosition(float Position)
{
	if (UScrollBox* Box = FindScrollBox())
	{
		Box->SetScrollOffset(FMath::Clamp(Position, 0.0f, 1.0f) * Box->GetScrollOffsetOfEnd());
	}
}

void UMT2ScrollBar::Move(float Pixels)
{
	if (UScrollBox* Box = FindScrollBox())
	{
		Box->SetScrollOffset(FMath::Clamp(Box->GetScrollOffset() + Pixels, 0.0f, Box->GetScrollOffsetOfEnd()));
	}
}

bool UMT2ScrollBar::IsUseless() const
{
	const UScrollBox* Box = FindScrollBox();
	return !Box || Box->GetScrollOffsetOfEnd() <= 0.0f;
}
