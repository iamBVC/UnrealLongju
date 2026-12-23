/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "UI/MT2NumberText.h"

#include "Config/MT2PathSettings.h"
#include "Rendering/DrawElements.h"
#include "UI/MT2UIStyle.h"
#include "Widgets/SLeafWidget.h"

namespace
{
	constexpr float DigitWidth = 5.0f;
	constexpr float DigitHeight = 7.0f;
	constexpr float HotkeyWidth = 8.0f;

	// "F1" to "F4", the captions of the quick slots, are single pictures.
	bool FindHotkey(const FString& Text, FVector2D& OutPosition)
	{
		const int32 Key = Text.Len() == 2 && Text[0] == TEXT('F') ? Text[1] - TEXT('1') : INDEX_NONE;
		OutPosition = Key < 2 ? FVector2D(496.0 + Key * HotkeyWidth, 19.0) : FVector2D(158.0 + (Key - 2) * HotkeyWidth, 37.0);
		return Key >= 0 && Key < 4;
	}

	// Upper left corner in taskbar.dds of each <character>.sub; false for a character without a picture.
	bool FindDigit(TCHAR Character, FVector2D& OutPosition)
	{
		static const TCHAR Row[] = TEXT("23456789gmp");
		if (Character == TEXT('0') || Character == TEXT('1'))
		{
			OutPosition = FVector2D(506.0, Character == TEXT('1') ? 7.0 : 0.0);
			return true;
		}
		const TCHAR* Found = Character ? FCString::Strchr(Row, FChar::ToLower(Character)) : nullptr;
		if (Found)
		{
			OutPosition = FVector2D(174.0 + (Found - Row) * DigitWidth, 37.0);
		}
		return Found != nullptr;
	}
}

class SMT2NumberText : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SMT2NumberText) {}
	SLATE_END_ARGS()

	void Construct(const FArguments&) {}

	void SetNumber(const FString& Text, UTexture2D* Texture)
	{
		Brushes.Reset();
		if (FVector2D Key; Texture && FindHotkey(Text, Key))
		{
			Brushes.Add(FMT2UIStyle::AtlasBrush(Texture, FMT2AtlasRegion(Key.X, Key.Y, Key.X + HotkeyWidth, Key.Y + DigitHeight)));
			Invalidate(EInvalidateWidgetReason::Layout);
			return;
		}
		for (const TCHAR Character : Text)
		{
			FVector2D Position;
			if (Texture && FindDigit(Character, Position))
			{
				Brushes.Add(FMT2UIStyle::AtlasBrush(Texture, FMT2AtlasRegion(
					Position.X, Position.Y, Position.X + DigitWidth, Position.Y + DigitHeight)));
			}
		}
		Invalidate(EInvalidateWidgetReason::Layout);
	}

	virtual FVector2D ComputeDesiredSize(float) const override
	{
		return FVector2D(Brushes.Num() == 1 ? Brushes[0].ImageSize.X : Brushes.Num() * DigitWidth, DigitHeight);
	}

	virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
		FSlateWindowElementList& Elements, int32 LayerId, const FWidgetStyle& Style, bool) const override
	{
		for (int32 Index = 0; Index < Brushes.Num(); ++Index)
		{
			FSlateDrawElement::MakeBox(Elements, LayerId, Geometry.ToPaintGeometry(
				FVector2f(Brushes[Index].ImageSize.X, DigitHeight), FSlateLayoutTransform(FVector2f(Index * DigitWidth, 0.0f))),
				&Brushes[Index], ESlateDrawEffect::None, Style.GetColorAndOpacityTint());
		}
		return LayerId;
	}

private:
	TArray<FSlateBrush> Brushes;
};

TSharedRef<SWidget> UMT2NumberText::RebuildWidget()
{
	Digits = FMT2UIStyle::LoadTexture(UMT2PathSettings::Path(TEXT("UI_TaskbarAtlas")));
	Number = SNew(SMT2NumberText);
	return Number.ToSharedRef();
}

void UMT2NumberText::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	if (Number)
	{
		Number->SetNumber(GetText().ToString(), Digits);
	}
}

void UMT2NumberText::SetText(FText InText)
{
	Super::SetText(InText);
	if (Number)
	{
		Number->SetNumber(InText.ToString(), Digits);
	}
}

void UMT2NumberText::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	Number.Reset();
}
