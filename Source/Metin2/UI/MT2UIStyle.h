/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "CoreMinimal.h"
#include "Components/Button.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Styling/SlateBrush.h"

class UCanvasPanel;
class UFont;
class UTexture2D;
class UWidget;
class UWidgetTree;

struct FMT2AtlasRegion
{
	float Left = 0.0f;
	float Top = 0.0f;
	float Right = 0.0f;
	float Bottom = 0.0f;

	FMT2AtlasRegion() = default;
	FMT2AtlasRegion(float InLeft, float InTop, float InRight, float InBottom)
		: Left(InLeft), Top(InTop), Right(InRight), Bottom(InBottom) {}

	FVector2D Size() const { return FVector2D(Right - Left, Bottom - Top); }
};

class UVerticalBox;

/** uiscript/questiondialog.py */
struct FMT2Question
{
	UCanvasPanel* Panel = nullptr;
	UTextBlock* Message = nullptr;
	UButton* Yes = nullptr;
	UButton* No = nullptr;
};

class METIN2_API FMT2UIStyle
{
public:
	// Pixel heights of the original fonts: "Tahoma:12" (almost every text), "Tahoma:14" and "Tahoma:9".
	static constexpr int32 TextPixels = 10;
	static constexpr int32 LargeTextPixels = 12;
	static constexpr int32 SmallTextPixels = 7;

	static const TCHAR* GetFontPath();
	static UFont* GetFont();
	static FSlateFontInfo Font(int32 Pixels = TextPixels);
	// Colour of a text line without its own, (0.78, 0.78, 0.78).
	static FLinearColor TextColor();
	// Colour ui.py gives the texts of the window scripts, (0.8549, 0.8549, 0.8549).
	static FLinearColor ScriptTextColor();

	static UTexture2D* LoadTexture(const TCHAR* ObjectPath);
	static FSlateBrush TextureBrush(UTexture2D* Texture, bool bTileHorizontal = false, bool bTileVertical = false);
	static FSlateBrush AtlasBrush(UTexture2D* Texture, const FMT2AtlasRegion& Region);
	static UImage* Image(UWidgetTree& Tree, UTexture2D* Texture, bool bTileHorizontal = false, bool bTileVertical = false);
	static UImage* AtlasImage(UWidgetTree& Tree, UTexture2D* Texture, const FMT2AtlasRegion& Region);
	static UButton* AtlasButton(UWidgetTree& Tree, UTexture2D* Texture, const FMT2AtlasRegion& Normal,
		const FMT2AtlasRegion& Hovered, const FMT2AtlasRegion& Pressed, const FText& Tooltip = FText::GetEmpty());
	static UButton* TextureButton(UWidgetTree& Tree, UTexture2D* Normal, UTexture2D* Hovered, UTexture2D* Pressed,
		const FText& Tooltip = FText::GetEmpty());
	// ui.py RadioButton: the chosen button of a group keeps its pressed picture. Only for atlas buttons.
	static void HoldButton(UButton* Button, bool bDown);
	// Whole number with dots between the thousands, localeInfo.NumberToMoneyString.
	static FText Number(int64 Amount);
	static FText Money(int64 Amount);
	// Height of a line the text widgets make in this font.
	static float LineHeight(int32 Pixels = TextPixels);
	// public/middle_button_01 to 03, 61x21, with its caption. It can be held down.
	static UButton* MiddleButton(UWidgetTree& Tree, const FText& Caption);
	// Gives the caption of a button the place the original gives it.
	static void PlaceCaption(UTextBlock* Caption, float ButtonHeight = 21.0f);
	// Shared board and title bar of the windows. Size and place are those of the slot.
	static UWidget* Board(UWidgetTree& Tree);
	static class UMT2TitleBarWidget* TitleBar(UWidgetTree& Tree, const FText& Title, float TextOffset = 0.0f);
	// Message and two buttons on a board in the middle of the screen, hidden at first.
	static FMT2Question Question(UWidgetTree& Tree, UCanvasPanel* Root);
	// ui.py Bar3D: a sunken dark field.
	static void PlaceBar3D(UWidgetTree& Tree, UCanvasPanel* Canvas, const FVector2D& Position, const FVector2D& Size);
	// uitooltip.py: thin board of at least this width; every line takes 17 pixels, centred and outlined.
	static UWidget* TooltipBoard(UWidgetTree& Tree, UVerticalBox* Lines, float Width);
	static void AddTooltipLine(UVerticalBox* Lines, UTextBlock* Line);
	static UTextBlock* Label(UWidgetTree& Tree, const FText& Text, int32 Pixels = TextPixels, ETextJustify::Type Justification = ETextJustify::Center);
	static UCanvasPanelSlot* Place(UCanvasPanel* Canvas, UWidget* Widget, const FVector2D& Position, const FVector2D& Size,
		const FAnchors& Anchors = FAnchors(0.0f), const FVector2D& Alignment = FVector2D::ZeroVector);

	// ui.py HorizontalBar: left cap, tiled center and right cap, 17px tall.
	static void PlaceHorizontalBar(UWidgetTree& Tree, UCanvasPanel* Canvas, const FVector2D& Position, float Width);

	// Recreates ui.py's ThinBoard: 16px corner images + tiled edge lines around a translucent black
	// base (BOARD_COLOR = black at 51% alpha) - the old tooltip/board background. Returns a panel
	// that auto-sizes around Content.
	static UWidget* ThinBoard(UWidgetTree& Tree, UWidget* Content, const FMargin& ContentPadding = FMargin(8.0f, 6.0f));
};
