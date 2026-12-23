/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "UI/MT2ThinBoard.h"

#include "Config/MT2PathSettings.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "UI/MT2UIStyle.h"
#include "Widgets/SLeafWidget.h"

class SMT2ThinBoard : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SMT2ThinBoard) {}
		SLATE_ARGUMENT(const TArray<FSlateBrush>*, Pieces)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args) { Pieces = *Args._Pieces; }

	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(2 * Corner); }

	virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
		FSlateWindowElementList& Elements, int32 LayerId, const FWidgetStyle& Style, bool) const override
	{
		const FVector2f Size = Geometry.GetLocalSize();
		const float X[] = {0.0f, Corner, FMath::Max(Corner, Size.X - Corner), Size.X};
		const float Y[] = {0.0f, Corner, FMath::Max(Corner, Size.Y - Corner), Size.Y};
		for (int32 Index = 0; Index < 9 && Index < Pieces.Num(); ++Index)
		{
			const int32 Column = Index % 3;
			const int32 Row = Index / 3;
			const FVector2f PieceSize(X[Column + 1] - X[Column], Y[Row + 1] - Y[Row]);
			if (PieceSize.X > 0.0f && PieceSize.Y > 0.0f)
			{
				FSlateDrawElement::MakeBox(Elements, LayerId, Geometry.ToPaintGeometry(
					PieceSize, FSlateLayoutTransform(FVector2f(X[Column], Y[Row]))), &Pieces[Index], ESlateDrawEffect::None,
					Style.GetColorAndOpacityTint() * Pieces[Index].TintColor.GetSpecifiedColor());
			}
		}
		return LayerId;
	}

private:
	static constexpr float Corner = 16.0f;
	TArray<FSlateBrush> Pieces;
};

TSharedRef<SWidget> UMT2ThinBoard::RebuildWidget()
{
	auto Pattern = [](const TCHAR* Name, bool bAcross, bool bDown)
	{
		return FMT2UIStyle::TextureBrush(FMT2UIStyle::LoadTexture(*UMT2PathSettings::Format(
			TEXT("ymir_work_ui_pattern_T_thinboard_Name"), TEXT("%s%s"), Name, Name)), bAcross, bDown);
	};
	FSlateBrush Middle = *FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
	Middle.TintColor = FLinearColor(0.0f, 0.0f, 0.0f, 0.51f);
	Pieces = {
		Pattern(TEXT("corner_lefttop"), false, false), Pattern(TEXT("line_top"), true, false), Pattern(TEXT("corner_righttop"), false, false),
		Pattern(TEXT("line_left"), false, true), Middle, Pattern(TEXT("line_right"), false, true),
		Pattern(TEXT("corner_leftbottom"), false, false), Pattern(TEXT("line_bottom"), true, false), Pattern(TEXT("corner_rightbottom"), false, false)};
	return SNew(SMT2ThinBoard).Pieces(&Pieces);
}
