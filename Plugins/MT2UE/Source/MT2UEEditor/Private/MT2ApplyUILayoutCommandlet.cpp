/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "MT2ApplyUILayoutCommandlet.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "Blueprint/WidgetTree.h"
#include "Components/ButtonSlot.h"
#include "Components/OverlaySlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/EditableTextBox.h"
#include "Components/MultiLineEditableTextBox.h"
#include "Components/Border.h"
#include "Components/CheckBox.h"
#include "Components/ComboBoxString.h"
#include "Components/Slider.h"
#include "Components/ProgressBar.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Dom/JsonObject.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "UI/MT2AtlasButton.h"
#include "UI/MT2AtlasImage.h"
#include "UI/MT2ScrollBar.h"
#include "UI/MT2UIStyle.h"
#include "UObject/SavePackage.h"
#include "WidgetBlueprint.h"

DEFINE_LOG_CATEGORY_STATIC(LogMT2UILayout, Log, All);

namespace MT2UILayout
{
	using FJson = TSharedPtr<FJsonObject>;

	TArray<double> Numbers(const FJson& Object, const TCHAR* Field)
	{
		TArray<double> Result;
		const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
		if (Object->TryGetArrayField(Field, Values))
		{
			for (const TSharedPtr<FJsonValue>& Value : *Values)
			{
				Result.Add(Value->AsNumber());
			}
		}
		return Result;
	}

	FLinearColor Color(const TArray<double>& Values)
	{
		// The original colours are display values.
		FLinearColor Result = FLinearColor::FromSRGBColor(FColor(
			FMath::RoundToInt(Values[0] * 255), FMath::RoundToInt(Values[1] * 255), FMath::RoundToInt(Values[2] * 255)));
		Result.A = Values.IsValidIndex(3) ? Values[3] : 1.0f;
		return Result;
	}

	bool SaveAsset(UObject* Asset)
	{
		UPackage* Package = Asset->GetOutermost();
		Package->MarkPackageDirty();
		FSavePackageArgs Args;
		Args.TopLevelFlags = RF_Public | RF_Standalone;
		return UPackage::SavePackage(Package, Asset, *FPackageName::LongPackageNameToFilename(
			Package->GetName(), FPackageName::GetAssetPackageExtension()), Args);
	}

	/** The original client uses the Tahoma of Windows; the asset only refers to that file and never contains it. */
	UFont* EnsureFont()
	{
		if (UFont* Existing = FMT2UIStyle::GetFont())
		{
			return Existing;
		}
		const FString PackageName = FPackageName::ObjectPathToPackageName(FString(FMT2UIStyle::GetFontPath()));
		UFont* Font = NewObject<UFont>(CreatePackage(*PackageName), *FPackageName::GetShortName(PackageName), RF_Public | RF_Standalone);
		Font->FontCacheType = EFontCacheType::Runtime;
		FCompositeFont& Composite = Font->GetMutableInternalCompositeFont();
		Composite.DefaultTypeface.AppendFont(TEXT("Regular"), TEXT("C:/Windows/Fonts/tahoma.ttf"), EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
		if (UObject* Fallback = LoadObject<UObject>(nullptr, TEXT("/Engine/EngineFonts/Faces/RobotoRegular.RobotoRegular")))
		{
			FTypefaceEntry Entry(TEXT("Regular"));
			Entry.Font = FFontData(Fallback);
			Composite.FallbackTypeface.Typeface.Fonts.Add(Entry);
		}
		FAssetRegistryModule::AssetCreated(Font);
		return SaveAsset(Font) ? Font : nullptr;
	}

	FSlateBrush Brush(const FJson& Image, FString& OutError)
	{
		FString Path;
		if (!Image->TryGetStringField(TEXT("texture"), Path))
		{
			// A plain rectangle.
			FSlateBrush Result;
			Result.TintColor = Color(Numbers(Image, TEXT("fill")));
			return Result;
		}
		UTexture2D* Texture = FMT2UIStyle::LoadTexture(*Path);
		if (!Texture)
		{
			OutError = TEXT("no texture ") + Path;
			return FSlateBrush();
		}
		const TArray<double> Region = Numbers(Image, TEXT("region"));
		const TArray<double> Tile = Numbers(Image, TEXT("tile"));
		FSlateBrush Result = Region.Num() == 4
			? FMT2UIStyle::AtlasBrush(Texture, FMT2AtlasRegion(Region[0], Region[1], Region[0] + Region[2], Region[1] + Region[3]))
			: FMT2UIStyle::TextureBrush(Texture, Tile.IsValidIndex(0) && Tile[0] > 0, Tile.IsValidIndex(1) && Tile[1] > 0);
		if (const TArray<double> Tint = Numbers(Image, TEXT("tint")); Tint.Num() >= 3)
		{
			Result.TintColor = Color(Tint);
		}
		return Result;
	}

	FMT2AtlasRect Rect(const FJson& Image)
	{
		const TArray<double> Region = Numbers(Image, TEXT("region"));
		return Region.Num() == 4 ? FMT2AtlasRect(Region[0], Region[1], Region[2], Region[3]) : FMT2AtlasRect(0, 0, 0, 0);
	}

	/** Takes a widget out of the tree for good; one that only lost its parent would still be listed as a variable. */
	void Discard(UWidgetTree* Tree, UWidget* Widget)
	{
		TArray<UWidget*> Inner;
		UWidgetTree::GetChildWidgets(Widget, Inner);
		Inner.Add(Widget);
		Tree->RemoveWidget(Widget);
		for (UWidget* Each : Inner)
		{
			Each->Rename(nullptr, GetTransientPackage(), REN_DontCreateRedirectors | REN_NonTransactional);
		}
	}

	void StyleText(UTextBlock* Text, const FJson& Item)
	{
		FString Value;
		if (Item->TryGetStringField(TEXT("text"), Value))
		{
			Text->SetText(FText::FromString(Value));
		}
		double Pixels = 10.0;
		Item->TryGetNumberField(TEXT("px"), Pixels);
		FSlateFontInfo Font = FMT2UIStyle::Font(Pixels);
		if (Item->HasField(TEXT("outline")))
		{
			Font.OutlineSettings = FFontOutlineSettings(1, FLinearColor::Black);
		}
		Text->SetFont(Font);
		if (const TArray<double> Tint = Numbers(Item, TEXT("color")); Tint.Num() >= 3)
		{
			Text->SetColorAndOpacity(Color(Tint));
		}
		Text->SetShadowOffset(FVector2D::ZeroVector);
		Text->SetShadowColorAndOpacity(FLinearColor::Transparent);
		if (Item->HasField(TEXT("auto")))
		{
			double Wrap = 0.0;
			Item->TryGetNumberField(TEXT("wrap"), Wrap);
			Text->SetAutoWrapText(false);
			Text->SetWrapTextAt(Wrap);
		}
		int32 Justify = 0;
		if (Item->TryGetNumberField(TEXT("justify"), Justify))
		{
			Text->SetJustification(ETextJustify::Type(Justify));
		}
	}

	bool StyleButton(UButton* Button, const FJson& Item, UWidgetTree* Tree, FString& OutError)
	{
		const TArray<TSharedPtr<FJsonValue>>* States = nullptr;
		if (Item->TryGetArrayField(TEXT("states"), States))
		{
			// up, over, down, disabled
			FSlateBrush Brushes[4];
			FString Textures[4];
			for (int32 Index = 0; Index < 4; ++Index)
			{
				Brushes[Index].DrawAs = ESlateBrushDrawType::NoDrawType;
				if (States->IsEmpty())
				{
					continue;
				}
				const FJson State = (*States)[States->IsValidIndex(Index) ? Index : 0]->AsObject();
				State->TryGetStringField(TEXT("texture"), Textures[Index]);
				Brushes[Index] = Brush(State, OutError);
			}
			FButtonStyle Style = Button->GetStyle();
			Style.SetNormal(Brushes[0]).SetHovered(Brushes[1]).SetPressed(Brushes[2]).SetDisabled(Brushes[3]);
			Style.SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0));
			Button->SetStyle(Style);
			Button->SetColorAndOpacity(FLinearColor::White);
			Button->SetBackgroundColor(FLinearColor::White);
			if (UMT2AtlasButton* Atlas = Cast<UMT2AtlasButton>(Button))
			{
				Atlas->AtlasTexture = nullptr;
				Atlas->bUseDisabledRegion = false;
				if (!States->IsEmpty() && Textures[0] == Textures[1] && Textures[0] == Textures[2] && Textures[0] == Textures[3]
					&& Rect((*States)[0]->AsObject()).IsValid())
				{
					auto Region = [States](int32 Index) { return Rect((*States)[States->IsValidIndex(Index) ? Index : 0]->AsObject()); };
					Atlas->DisabledRegion = Region(3);
					Atlas->bUseDisabledRegion = true;
					Atlas->SetAtlasRegions(FMT2UIStyle::LoadTexture(*Textures[0]), Region(0), Region(1), Region(2));
				}
			}
			Button->IsFocusable = false;
		}

		const TSharedPtr<FJsonObject>* Label = nullptr;
		if (Item->TryGetObjectField(TEXT("label"), Label))
		{
			UTextBlock* Text = Cast<UTextBlock>(Button->GetContent());
			if (!Text)
			{
				FString Name = Button->GetName() + TEXT("Label");
				(*Label)->TryGetStringField(TEXT("name"), Name);
				Text = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName(*Name));
				Button->SetContent(Text);
			}
			StyleText(Text, *Label);
			if (UButtonSlot* Slot = Cast<UButtonSlot>(Text->Slot))
			{
				int32 Side = 0;
				(*Label)->TryGetNumberField(TEXT("side"), Side);
				// Without "side" the caption is centred; otherwise it stands that far from the right (left when negative).
				Slot->SetPadding(FMargin(FMath::Max(0, -Side), (*Label)->GetNumberField(TEXT("top")), FMath::Max(0, Side), 0));
				Slot->SetHorizontalAlignment(Side > 0 ? HAlign_Right : Side < 0 ? HAlign_Left : HAlign_Center);
				Slot->SetVerticalAlignment(VAlign_Top);
			}
		}
		else if (Item->HasTypedField<EJson::Array>(TEXT("states")) && Item->HasField(TEXT("clear_label")))
		{
			for (UWidget* Child : Button->GetAllChildren())
			{
				Discard(Tree, Child);
			}
		}
		return OutError.IsEmpty();
	}

	/** Text of the original edit lines: no box of their own. */
	void PlainEditStyle(FEditableTextBoxStyle& Style, const FJson& Item)
	{
		FSlateBrush None;
		None.DrawAs = ESlateBrushDrawType::NoDrawType;
		Style.SetBackgroundImageNormal(None).SetBackgroundImageHovered(None).SetBackgroundImageFocused(None).SetBackgroundImageReadOnly(None);
		Style.SetFont(FMT2UIStyle::Font(Item->GetNumberField(TEXT("px"))));
		Style.SetPadding(FMargin(0));
		const FLinearColor TextColor = Color(Numbers(Item, TEXT("color")));
		Style.SetForegroundColor(TextColor).SetFocusedForegroundColor(TextColor).SetReadOnlyForegroundColor(TextColor);
		Style.TextStyle.SetColorAndOpacity(TextColor);
	}

	/** Another class for a widget that keeps its name. Its contents are lost. */
	bool NeedsClass(const UWidget* Widget, const FString& Type)
	{
		return Type.StartsWith(TEXT("/")) && Widget->GetClass()->GetPathName() != Type;
	}

	bool ApplyItem(UWidget* Widget, const FJson& Item, UWidgetTree* Tree, FString& OutError)
	{
		if (UButton* Button = Cast<UButton>(Widget))
		{
			if (!StyleButton(Button, Item, Tree, OutError))
			{
				return false;
			}
		}
		else if (UImage* Image = Cast<UImage>(Widget))
		{
			if (Item->HasField(TEXT("texture")) || Item->HasField(TEXT("fill")))
			{
				if (UMT2AtlasImage* Atlas = Cast<UMT2AtlasImage>(Image))
				{
					FString Path;
					Item->TryGetStringField(TEXT("texture"), Path);
					Atlas->AtlasRegion = Rect(Item);
					Atlas->AtlasTexture = Atlas->AtlasRegion.IsValid() ? FMT2UIStyle::LoadTexture(*Path) : nullptr;
				}
				Image->SetBrush(Brush(Item, OutError));
				Image->SetColorAndOpacity(FLinearColor::White);
			}
		}
		else if (UTextBlock* Text = Cast<UTextBlock>(Widget))
		{
			if (Item->HasField(TEXT("px")))
			{
				StyleText(Text, Item);
			}
		}
		else if (UEditableTextBox* Edit = Cast<UEditableTextBox>(Widget))
		{
			if (Item->HasField(TEXT("px")))
			{
				FEditableTextBoxStyle Style = Edit->GetWidgetStyle();
				PlainEditStyle(Style, Item);
				Edit->SetWidgetStyle(Style);
				int32 Justify = 0;
				Item->TryGetNumberField(TEXT("justify"), Justify);
				Edit->SetJustification(ETextJustify::Type(Justify));
			}
		}
		else if (UMultiLineEditableTextBox* Lines = Cast<UMultiLineEditableTextBox>(Widget))
		{
			if (Item->HasField(TEXT("px")))
			{
				FEditableTextBoxStyle Style = Lines->WidgetStyle;
				PlainEditStyle(Style, Item);
				Lines->WidgetStyle = Style;
			}
		}
		else if (UBorder* Border = Cast<UBorder>(Widget))
		{
			if (Item->HasField(TEXT("texture")) || Item->HasField(TEXT("fill")))
			{
				Border->SetBrush(Brush(Item, OutError));
				Border->SetBrushColor(FLinearColor::White);
				Border->SetPadding(FMargin(0));
			}
		}
		else if (USizeBox* Box = Cast<USizeBox>(Widget))
		{
			if (const TArray<double> Size = Numbers(Item, TEXT("size")); Size.Num() == 2)
			{
				Box->SetWidthOverride(Size[0]);
				Box->SetHeightOverride(Size[1]);
			}
		}
		else if (UScrollBox* Scroll = Cast<UScrollBox>(Widget))
		{
			if (Item->HasField(TEXT("no_bar")))
			{
				Scroll->SetScrollBarVisibility(ESlateVisibility::Collapsed);
			}
		}
		else if (UMT2ScrollBar* Scroller = Cast<UMT2ScrollBar>(Widget))
		{
			Scroller->ScrollBoxName = FName(*Item->GetStringField(TEXT("target")));
			for (const TPair<const TCHAR*, FSlateBrush*>& Part : {TPair<const TCHAR*, FSlateBrush*>(TEXT("up"), &Scroller->UpBrush),
				TPair<const TCHAR*, FSlateBrush*>(TEXT("down"), &Scroller->DownBrush), TPair<const TCHAR*, FSlateBrush*>(TEXT("grip"), &Scroller->GripBrush),
				TPair<const TCHAR*, FSlateBrush*>(TEXT("base"), &Scroller->BaseBrush)})
			{
				const TSharedPtr<FJsonObject>* Picture = nullptr;
				*Part.Value = Item->TryGetObjectField(Part.Key, Picture) ? Brush(*Picture, OutError) : FSlateBrush();
			}
			Scroller->bHideWhenUseless = Item->HasField(TEXT("hide"));
		}
		else if (USlider* Slider = Cast<USlider>(Widget))
		{
			if (const TSharedPtr<FJsonObject>* Thumb = nullptr; Item->TryGetObjectField(TEXT("thumb"), Thumb))
			{
				// The bar is a picture of its own.
				FSlateBrush None;
				None.DrawAs = ESlateBrushDrawType::NoDrawType;
				const FSlateBrush Grip = Brush(*Thumb, OutError);
				FSliderStyle Style = Slider->GetWidgetStyle();
				Style.SetNormalBarImage(None).SetHoveredBarImage(None).SetDisabledBarImage(None);
				Style.SetNormalThumbImage(Grip).SetHoveredThumbImage(Grip).SetDisabledThumbImage(Grip);
				Slider->SetWidgetStyle(Style);
				Slider->SetSliderHandleColor(FLinearColor::White);
				Slider->SetIndentHandle(true);
			}
		}
		else if (UCheckBox* CheckBox = Cast<UCheckBox>(Widget))
		{
			if (const TSharedPtr<FJsonObject>* Mark = nullptr; Item->TryGetObjectField(TEXT("check"), Mark))
			{
				FSlateBrush Empty;
				Empty.TintColor = FLinearColor(0.0f, 0.0f, 0.0f, 0.6f);
				Empty.ImageSize = FVector2D(24.0, 18.0);
				const FSlateBrush Checked = Brush(*Mark, OutError);
				FCheckBoxStyle Style = CheckBox->GetWidgetStyle();
				Style.SetCheckBoxType(ESlateCheckBoxType::CheckBox);
				Style.SetUncheckedImage(Empty).SetUncheckedHoveredImage(Empty).SetUncheckedPressedImage(Empty);
				Style.SetCheckedImage(Checked).SetCheckedHoveredImage(Checked).SetCheckedPressedImage(Checked);
				CheckBox->SetWidgetStyle(Style);
			}
		}
		else if (UComboBoxString* Combo = Cast<UComboBoxString>(Widget))
		{
			if (Item->HasField(TEXT("combo")))
			{
				// ui.py SlotBar with a line of text.
				auto Shade = [](float Grey, float Line)
				{
					FSlateBrush Back;
					Back.DrawAs = ESlateBrushDrawType::RoundedBox;
					Back.TintColor = FLinearColor(Grey, Grey, Grey);
					Back.OutlineSettings = FSlateBrushOutlineSettings(FVector4(0, 0, 0, 0), FLinearColor(Line, Line, Line), 1.0f);
					return Back;
				};
				FComboBoxStyle Style = Combo->GetWidgetStyle();
				Style.ComboButtonStyle.ButtonStyle.SetNormal(Shade(0.0f, 0.1f)).SetHovered(Shade(0.01f, 0.2f)).SetPressed(Shade(0.02f, 0.2f));
				Style.ComboButtonStyle.ButtonStyle.SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0));
				Style.ComboButtonStyle.SetMenuBorderBrush(Shade(0.0f, 0.2f)).SetContentPadding(FMargin(3, 2)).SetDownArrowPadding(FMargin(0, 0, 3, 0));
				Combo->SetWidgetStyle(Style);
				const FLinearColor TextColor = FMT2UIStyle::ScriptTextColor();
				FTableRowStyle Row = Combo->GetItemStyle();
				Row.SetTextColor(TextColor).SetSelectedTextColor(FLinearColor::White);
				Combo->SetItemStyle(Row);
				const FSlateFontInfo Font = FMT2UIStyle::Font();
				const FSlateColor Foreground = TextColor;
				if (const FStructProperty* Property = FindFProperty<FStructProperty>(Combo->GetClass(), TEXT("Font")))
				{
					Property->CopyCompleteValue(Property->ContainerPtrToValuePtr<void>(Combo), &Font);
				}
				if (const FStructProperty* Property = FindFProperty<FStructProperty>(Combo->GetClass(), TEXT("ForegroundColor")))
				{
					Property->CopyCompleteValue(Property->ContainerPtrToValuePtr<void>(Combo), &Foreground);
				}
				Combo->SetContentPadding(FMargin(3, 2));
			}
		}
		else if (UProgressBar* Bar = Cast<UProgressBar>(Widget))
		{
			if (Item->HasField(TEXT("texture")))
			{
				FProgressBarStyle Style = Bar->GetWidgetStyle();
				FSlateBrush None;
				None.DrawAs = ESlateBrushDrawType::NoDrawType;
				Style.SetBackgroundImage(None).SetFillImage(Brush(Item, OutError)).SetEnableFillAnimation(false);
				Bar->SetWidgetStyle(Style);
				Bar->SetFillColorAndOpacity(FLinearColor::White);
				Bar->SetBarFillStyle(EProgressBarFillStyle::Mask);
			}
		}
		if (FString Tip; Item->TryGetStringField(TEXT("tooltip"), Tip))
		{
			Widget->SetToolTipText(FText::FromString(Tip));
		}
		int32 Visibility = 0;
		if (Item->TryGetNumberField(TEXT("visibility"), Visibility))
		{
			Widget->SetVisibility(ESlateVisibility(Visibility));
		}
		if (UCanvasPanelSlot* Slot = Cast<UCanvasPanelSlot>(Widget->Slot))
		{
			if (const TArray<double> Box = Numbers(Item, TEXT("box")); Box.Num() == 4)
			{
				const TArray<double> Anchors = Numbers(Item, TEXT("anchors"));
				const TArray<double> Align = Numbers(Item, TEXT("align"));
				Slot->SetAnchors(Anchors.Num() == 4 ? FAnchors(Anchors[0], Anchors[1], Anchors[2], Anchors[3]) : FAnchors(0));
				Slot->SetAlignment(Align.Num() == 2 ? FVector2D(Align[0], Align[1]) : FVector2D::ZeroVector);
				Slot->SetOffsets(FMargin(Box[0], Box[1], Box[2], Box[3]));
				Slot->SetAutoSize(Item->HasField(TEXT("auto")));
			}
		}
		return OutError.IsEmpty();
	}

	UWidget* Construct(UWidgetTree* Tree, const FJson& Item, const FName Name)
	{
		const FString Type = Item->GetStringField(TEXT("type"));
		UClass* Class = Type == TEXT("text") ? UTextBlock::StaticClass() : Type == TEXT("button") ? UMT2AtlasButton::StaticClass()
			: Type == TEXT("canvas") ? UCanvasPanel::StaticClass() : Type != TEXT("image") ? LoadClass<UWidget>(nullptr, *Type)
			: Rect(Item).IsValid() ? UMT2AtlasImage::StaticClass() : UImage::StaticClass();
		return Class ? Tree->ConstructWidget<UWidget>(Class, Name) : nullptr;
	}

	bool ApplyCanvas(UWidgetBlueprint* BP, const FJson& Canvas, FString& OutError)
	{
		UWidgetTree* Tree = BP->WidgetTree;
		const FString CanvasName = Canvas->GetStringField(TEXT("canvas"));
		UCanvasPanel* Panel = Cast<UCanvasPanel>(CanvasName.IsEmpty() ? Tree->RootWidget.Get() : Tree->FindWidget(FName(*CanvasName)));
		if (!Panel)
		{
			OutError = TEXT("no canvas ") + CanvasName;
			return false;
		}

		const TArray<TSharedPtr<FJsonValue>>& Items = Canvas->GetArrayField(TEXT("items"));
		const bool bReplace = Canvas->HasField(TEXT("replace"));
		TArray<UWidget*> Old = Panel->GetAllChildren();
		TArray<TPair<UWidget*, FAnchorData>> Kept;
		TSet<UWidget*> Used;
		for (const TSharedPtr<FJsonValue>& Value : Items)
		{
			const FJson Item = Value->AsObject();
			const FName Name(*Item->GetStringField(TEXT("name")));
			UWidget* Widget = Tree->FindWidget(Name);
			FString Type;
			Item->TryGetStringField(TEXT("type"), Type);
			// Generated decoration is always made again.
			if (Widget && Name.ToString().StartsWith(TEXT("Legacy_")))
			{
				Discard(Tree, Widget);
				Old.Remove(Widget);
				Widget = nullptr;
			}
			if (Widget && NeedsClass(Widget, Type))
			{
				Old.Remove(Widget);
				Discard(Tree, Widget);
				Widget = nullptr;
			}
			UCanvasPanelSlot* Before = Widget ? Cast<UCanvasPanelSlot>(Widget->Slot) : nullptr;
			if (Widget && Type == TEXT("button") && Widget->GetClass() == UButton::StaticClass())
			{
				// Atlas buttons can be held down (tabs). The caption moves along.
				UButton* Plain = CastChecked<UButton>(Widget);
				UWidget* Caption = Plain->GetContent();
				Old.Remove(Plain);
				Plain->ClearChildren();
				Discard(Tree, Plain);
				UMT2AtlasButton* Atlas = Tree->ConstructWidget<UMT2AtlasButton>(UMT2AtlasButton::StaticClass(), Name);
				Atlas->bIsVariable = true;
				if (Caption)
				{
					Atlas->SetContent(Caption);
				}
				Widget = Atlas;
				Before = nullptr;
			}
			if (!Widget)
			{
				if (Type.IsEmpty())
				{
					OutError = TEXT("no widget ") + Name.ToString();
					return false;
				}
				Widget = Construct(Tree, Item, Name);
				if (!Widget)
				{
					OutError = TEXT("cannot make ") + Type;
					return false;
				}
				Widget->bIsVariable = !Name.ToString().StartsWith(TEXT("Legacy_"));
			}
			// Adding again keeps the drawing order of the list.
			FAnchorData Layout;
			bool bAuto = false;
			const UCanvasPanelSlot* OldSlot = Before;
			if (OldSlot) { Layout = OldSlot->GetLayout(); bAuto = OldSlot->GetAutoSize(); }
			Widget->RemoveFromParent();
			UCanvasPanelSlot* Slot = Panel->AddChildToCanvas(Widget);
			if (OldSlot) { Slot->SetLayout(Layout); Slot->SetAutoSize(bAuto); }
			if (!ApplyItem(Widget, Item, Tree, OutError))
			{
				OutError = Name.ToString() + TEXT(": ") + OutError;
				return false;
			}
			Used.Add(Widget);
		}
		for (UWidget* Widget : Old)
		{
			if (Used.Contains(Widget) || Widget->GetParent() != Panel)
			{
				continue;
			}
			if (bReplace)
			{
				UE_LOG(LogMT2UILayout, Display, TEXT("%s: removes %s"), *BP->GetName(), *Widget->GetName());
				Discard(Tree, Widget);
			}
		}
		return true;
	}

	/** Widgets outside a canvas: a new class ("type") for a widget that keeps its place, its look and its slot padding. */
	bool ApplyEdit(UWidgetBlueprint* BP, const FJson& Item, FString& OutError)
	{
		UWidgetTree* Tree = BP->WidgetTree;
		const FName Name(*Item->GetStringField(TEXT("name")));
		UWidget* Widget = Tree->FindWidget(Name);
		if (!Widget)
		{
			OutError = TEXT("no widget ") + Name.ToString();
			return false;
		}
		FString Type;
		if (Item->TryGetStringField(TEXT("type"), Type) && NeedsClass(Widget, Type))
		{
			UClass* Class = LoadClass<UWidget>(nullptr, *Type);
			UPanelWidget* Parent = Widget->GetParent();
			if (!Class || !Parent)
			{
				OutError = TEXT("cannot make ") + Type;
				return false;
			}
			const int32 Index = Parent->GetChildIndex(Widget);
			Widget->Rename(nullptr, GetTransientPackage(), REN_DontCreateRedirectors | REN_NonTransactional);
			UWidget* New = Tree->ConstructWidget<UWidget>(Class, Name);
			New->bIsVariable = true;
			Parent->ReplaceChildAt(Index, New);
			Widget = New;
		}
		if (!ApplyItem(Widget, Item, Tree, OutError))
		{
			return false;
		}
		if (const TArray<double> Padding = Numbers(Item, TEXT("padding")); Padding.Num() == 4)
		{
			const FMargin Margin(Padding[0], Padding[1], Padding[2], Padding[3]);
			if (UOverlaySlot* Overlay = Cast<UOverlaySlot>(Widget->Slot)) { Overlay->SetPadding(Margin); }
			else if (UButtonSlot* Inner = Cast<UButtonSlot>(Widget->Slot)) { Inner->SetPadding(Margin); }
			else { OutError = TEXT("no slot with padding"); return false; }
		}
		if (const TArray<double> Place = Numbers(Item, TEXT("place")); Place.Num() == 2)
		{
			if (UOverlaySlot* Overlay = Cast<UOverlaySlot>(Widget->Slot))
			{
				Overlay->SetHorizontalAlignment(EHorizontalAlignment(int32(Place[0])));
				Overlay->SetVerticalAlignment(EVerticalAlignment(int32(Place[1])));
			}
		}
		return true;
	}

	/** Tahoma replaces the engine font of every text; sizes follow the three fonts of the original client. */
	void ApplyFont(UWidgetTree* Tree)
	{
		Tree->ForEachWidget([](UWidget* Widget)
		{
			auto Convert = [](const FSlateFontInfo& Old)
			{
				if (Old.FontObject == FMT2UIStyle::GetFont())
				{
					return Old;
				}
				FSlateFontInfo Result = FMT2UIStyle::Font(Old.Size <= 7 ? 7 : Old.Size <= 10 ? 10 : Old.Size <= 13 ? 12 : FMath::RoundToInt(Old.Size));
				Result.OutlineSettings = Old.OutlineSettings;
				return Result;
			};
			if (UTextBlock* Text = Cast<UTextBlock>(Widget))
			{
				Text->SetFont(Convert(Text->GetFont()));
			}
			else if (UEditableTextBox* Edit = Cast<UEditableTextBox>(Widget))
			{
				FEditableTextBoxStyle Style = Edit->GetWidgetStyle();
				Style.SetFont(Convert(Style.TextStyle.Font));
				Edit->SetWidgetStyle(Style);
			}
		});
	}

	/** The variables of a widget Blueprint are listed by name; keep the list in step with the tree. */
	void RefreshVariables(UWidgetBlueprint* BP)
	{
		TSet<FName> Names;
		BP->ForEachSourceWidget([&Names](UWidget* Widget) { Names.Add(Widget->GetFName()); });
		for (auto It = BP->WidgetVariableNameToGuidMap.CreateIterator(); It; ++It)
		{
			if (!Names.Contains(It.Key()))
			{
				It.RemoveCurrent();
			}
		}
		for (const FName Name : Names)
		{
			if (!BP->WidgetVariableNameToGuidMap.Contains(Name))
			{
				BP->WidgetVariableNameToGuidMap.Add(Name, FGuid::NewDeterministicGuid(BP->GetPathName() + TEXT(".") + Name.ToString()));
			}
		}
	}
}

UMT2ApplyUILayoutCommandlet::UMT2ApplyUILayoutCommandlet()
{
	IsClient = false;
	IsEditor = true;
	IsServer = false;
	LogToConsole = true;
}

int32 UMT2ApplyUILayoutCommandlet::Main(const FString& Params)
{
	using namespace MT2UILayout;
	FString File, Text;
	FJson Layout;
	if (!FParse::Value(*Params, TEXT("Layout="), File) || !FFileHelper::LoadFileToString(Text, *File)
		|| !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Layout) || !Layout)
	{
		UE_LOG(LogMT2UILayout, Error, TEXT("-Layout=<json> is needed: %s"), *File);
		return 1;
	}
	if (!EnsureFont())
	{
		UE_LOG(LogMT2UILayout, Error, TEXT("The UI font could not be made"));
		return 1;
	}

	int32 Failures = 0;
	for (const TSharedPtr<FJsonValue>& Value : Layout->GetArrayField(TEXT("widgets")))
	{
		const FJson Entry = Value->AsObject();
		const FString Path = Entry->GetStringField(TEXT("asset"));
		UWidgetBlueprint* BP = LoadObject<UWidgetBlueprint>(nullptr, *Path);
		if (!BP || !BP->WidgetTree)
		{
			UE_LOG(LogMT2UILayout, Error, TEXT("No widget Blueprint %s"), *Path);
			++Failures;
			continue;
		}
		BP->Modify();
		ApplyFont(BP->WidgetTree);
		FString Error;
		for (const TSharedPtr<FJsonValue>& Canvas : Entry->GetArrayField(TEXT("canvases")))
		{
			if (!ApplyCanvas(BP, Canvas->AsObject(), Error))
			{
				break;
			}
		}
		const TArray<TSharedPtr<FJsonValue>>* Edits = nullptr;
		if (Error.IsEmpty() && Entry->TryGetArrayField(TEXT("edits"), Edits))
		{
			for (const TSharedPtr<FJsonValue>& Edit : *Edits)
			{
				if (!ApplyEdit(BP, Edit->AsObject(), Error))
				{
					break;
				}
			}
		}
		if (Error.IsEmpty())
		{
			RefreshVariables(BP);
			FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
			FKismetEditorUtilities::CompileBlueprint(BP);
			if (BP->Status == BS_Error)
			{
				Error = TEXT("does not compile");
			}
		}
		if (const FJson* Defaults = nullptr; Error.IsEmpty() && Entry->TryGetObjectField(TEXT("defaults"), Defaults))
		{
			// Properties of the widget class itself, written as in the property window.
			UObject* Default = BP->GeneratedClass->GetDefaultObject();
			for (const auto& Pair : (*Defaults)->Values)
			{
				const FString Name(*Pair.Key);
				FProperty* Property = BP->GeneratedClass->FindPropertyByName(FName(*Name));
				if (!Property || !Property->ImportText_InContainer(*Pair.Value->AsString(), Default, Default, PPF_None))
				{
					Error = TEXT("cannot set ") + Name;
				}
			}
		}
		if (Error.IsEmpty() && !SaveAsset(BP))
		{
			Error = TEXT("was not saved");
		}
		if (Error.IsEmpty())
		{
			UE_LOG(LogMT2UILayout, Display, TEXT("%s: done"), *BP->GetName());
		}
		else
		{
			UE_LOG(LogMT2UILayout, Error, TEXT("%s: %s"), *BP->GetName(), *Error);
			++Failures;
		}
	}
	return Failures;
}
