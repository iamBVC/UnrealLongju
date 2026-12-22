/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "UI/MT2NativeWindow.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Config/MT2PathSettings.h"
#include "Engine/Texture2D.h"
#include "InputCoreTypes.h"
#include "UI/MT2TitleBarWidget.h"
#include "UI/MT2UIStyle.h"

namespace
{
	FVector2D GetArtSize(const UTexture2D* Texture)
	{
		return Texture ? FVector2D(Texture->GetSurfaceWidth(), Texture->GetSurfaceHeight()) : FVector2D(32.0);
	}

	UButton* MakeAnswerButton(UWidgetTree& Tree, const FText& Label)
	{
		// The original client's middle_button_01 to 03.
		UButton* Button = FMT2UIStyle::AtlasButton(Tree, FMT2UIStyle::LoadTexture(UMT2PathSettings::Path(TEXT("UI_PublicAtlas"))),
			FMT2AtlasRegion(194.0f, 142.0f, 255.0f, 163.0f), FMT2AtlasRegion(88.0f, 181.0f, 149.0f, 202.0f),
			FMT2AtlasRegion(149.0f, 181.0f, 210.0f, 202.0f));
		Button->AddChild(FMT2UIStyle::Label(Tree, Label, 10));
		return Button;
	}
}

UTexture2D* UMT2NativeWindow::LoadArtTexture(const FString& Name)
{
	return FMT2UIStyle::LoadTexture(*UMT2PathSettings::Format(TEXT("UI_DragonSoulTexture"), TEXT("%s%s"), *Name, *Name));
}

TSharedRef<SWidget> UMT2NativeWindow::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>();
		// The root covers the screen, so only the window itself may take the mouse.
		Root->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		WidgetTree->RootWidget = Root;

		UTexture2D* Background = LoadArt(BackgroundArt);
		const FVector2D Size = GetArtSize(Background);
		Window = WidgetTree->ConstructWidget<UCanvasPanel>();
		WindowSlot = FMT2UIStyle::Place(Root, Window, StartPosition, Size, FAnchors(0.5f), FVector2D(0.5));
		AddImage(Background, FVector2D::ZeroVector)->SetVisibility(ESlateVisibility::Visible);

		if (UClass* TitleClass = LoadClass<UMT2TitleBarWidget>(nullptr, UMT2PathSettings::Path(TEXT("UI_MT2TitleBar"))))
		{
			UMT2TitleBarWidget* TitleBar = WidgetTree->ConstructWidget<UMT2TitleBarWidget>(TitleClass);
			TitleBar->InitializeTitleBar(Size.X - 16.0, Title);
			TitleBar->OnCloseClicked.AddUniqueDynamic(this, &UMT2NativeWindow::HandleCloseClicked);
			FMT2UIStyle::Place(Window, TitleBar, FVector2D(8.0, 7.0), FVector2D(Size.X - 16.0, 22.0));
		}
		BuildContent();

		QuestionPanel = WidgetTree->ConstructWidget<UBorder>();
		QuestionPanel->SetBrushColor(FLinearColor(0.05f, 0.05f, 0.06f, 0.98f));
		QuestionPanel->SetPadding(FMargin(10.0f));
		QuestionPanel->SetVisibility(ESlateVisibility::Collapsed);
		UCanvasPanelSlot* PanelSlot = FMT2UIStyle::Place(Root, QuestionPanel, FVector2D::ZeroVector, FVector2D::ZeroVector, FAnchors(0.5f), FVector2D(0.5));
		PanelSlot->SetAutoSize(true);
		PanelSlot->SetZOrder(100);
		UCanvasPanel* Question = WidgetTree->ConstructWidget<UCanvasPanel>();
		QuestionPanel->SetContent(Question);
		QuestionText = FMT2UIStyle::Label(*WidgetTree, FText::GetEmpty(), 10);
		QuestionText->SetAutoWrapText(true);
		FMT2UIStyle::Place(Question, QuestionText, FVector2D::ZeroVector, FVector2D(300.0, 52.0));
		UButton* Yes = MakeAnswerButton(*WidgetTree, NSLOCTEXT("MT2NativeWindow", "Yes", "Yes"));
		Yes->OnClicked.AddUniqueDynamic(this, &UMT2NativeWindow::HandleYes);
		FMT2UIStyle::Place(Question, Yes, FVector2D(60.0, 58.0), FVector2D(80.0, 24.0));
		UButton* No = MakeAnswerButton(*WidgetTree, NSLOCTEXT("MT2NativeWindow", "No", "No"));
		No->OnClicked.AddUniqueDynamic(this, &UMT2NativeWindow::HandleNo);
		FMT2UIStyle::Place(Question, No, FVector2D(160.0, 58.0), FVector2D(80.0, 24.0));

		SetVisibility(ESlateVisibility::Collapsed);
		SetIsFocusable(true);
	}
	return Super::RebuildWidget();
}

void UMT2NativeWindow::Open()
{
	TakeWidget();
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);
}

void UMT2NativeWindow::Close()
{
	HandleNo();
	SetVisibility(ESlateVisibility::Collapsed);
}

void UMT2NativeWindow::AddCell(const FVector2D& Position)
{
	// Visible only while filled, so that empty cells show no tooltip. Clicks go through the window.
	UImage* Icon = WidgetTree->ConstructWidget<UImage>();
	Icon->SetVisibility(ESlateVisibility::Hidden);
	FMT2UIStyle::Place(Window, Icon, Position, FVector2D(CellSize));
	CellIcons.Add(Icon);
	CellPositions.Add(Position);
}

void UMT2NativeWindow::SetCell(int32 Cell, UTexture2D* Icon, UWidget* Tooltip, const FLinearColor& Tint)
{
	CellIcons[Cell]->SetVisibility(Icon ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
	CellIcons[Cell]->SetToolTip(Tooltip);
	if (Icon)
	{
		CellIcons[Cell]->SetBrush(FMT2UIStyle::TextureBrush(Icon));
		CellIcons[Cell]->SetColorAndOpacity(Tint);
	}
}

UImage* UMT2NativeWindow::AddImage(UTexture2D* Texture, const FVector2D& Position)
{
	UImage* Image = FMT2UIStyle::Image(*WidgetTree, Texture);
	Image->SetVisibility(ESlateVisibility::HitTestInvisible);
	FMT2UIStyle::Place(Window, Image, Position, GetArtSize(Texture));
	return Image;
}

UTextBlock* UMT2NativeWindow::AddLabel(const FVector2D& Position, const FVector2D& Size, ETextJustify::Type Justification)
{
	UTextBlock* Label = FMT2UIStyle::Label(*WidgetTree, FText::GetEmpty(), 9, Justification);
	Label->SetVisibility(ESlateVisibility::HitTestInvisible);
	FMT2UIStyle::Place(Window, Label, Position, Size);
	return Label;
}

UButton* UMT2NativeWindow::AddButton(const FString& Normal, const FString& Hovered, const FString& Pressed,
	const FVector2D& Position, const FText& Label)
{
	UButton* Button = FMT2UIStyle::TextureButton(*WidgetTree, LoadArt(Normal), LoadArt(Hovered), LoadArt(Pressed));
	if (!Label.IsEmpty())
	{
		UTextBlock* Text = FMT2UIStyle::Label(*WidgetTree, Label, 8);
		Button->AddChild(Text);
		if (UButtonSlot* TextSlot = Cast<UButtonSlot>(Text->Slot))
		{
			TextSlot->SetPadding(FMargin(0.0f));
			TextSlot->SetHorizontalAlignment(HAlign_Center);
			TextSlot->SetVerticalAlignment(VAlign_Center);
		}
	}
	FMT2UIStyle::Place(Window, Button, Position, GetArtSize(LoadArt(Normal)));
	return Button;
}

void UMT2NativeWindow::SetButtonArt(UButton* Button, const FString& Normal, const FString& Hovered, const FString& Pressed)
{
	FButtonStyle Style = Button->GetStyle();
	Style.SetNormal(FMT2UIStyle::TextureBrush(LoadArtTexture(Normal)));
	Style.SetHovered(FMT2UIStyle::TextureBrush(LoadArtTexture(Hovered)));
	Style.SetPressed(FMT2UIStyle::TextureBrush(LoadArtTexture(Pressed)));
	Button->SetStyle(Style);
}

void UMT2NativeWindow::Ask(const FText& Question, TFunction<void()> OnYes)
{
	PendingAnswer = MoveTemp(OnYes);
	QuestionText->SetText(Question);
	QuestionPanel->SetVisibility(ESlateVisibility::Visible);
}

void UMT2NativeWindow::HandleYes()
{
	const TFunction<void()> Answer = MoveTemp(PendingAnswer);
	HandleNo();
	if (Answer) { Answer(); }
}

void UMT2NativeWindow::HandleNo()
{
	PendingAnswer = nullptr;
	if (QuestionPanel) { QuestionPanel->SetVisibility(ESlateVisibility::Collapsed); }
}

FReply UMT2NativeWindow::NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() != EKeys::Escape || !IsOpen()) { return Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent); }
	if (QuestionPanel->GetVisibility() == ESlateVisibility::Visible) { HandleNo(); }
	else { Close(); }
	return FReply::Handled();
}

FReply UMT2NativeWindow::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	const FVector2D Mouse = Window->GetCachedGeometry().AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());
	const bool bRightButton = InMouseEvent.GetEffectingButton() == EKeys::RightMouseButton;
	for (int32 Cell = 0; Cell < CellPositions.Num(); ++Cell)
	{
		const FVector2D Local = Mouse - CellPositions[Cell];
		if (Local.X >= 0.0 && Local.Y >= 0.0 && Local.X < CellSize && Local.Y < CellSize)
		{
			HandleCellClicked(Cell, bRightButton);
			return FReply::Handled();
		}
	}
	if (!bRightButton && Mouse.Y >= 0.0 && Mouse.Y <= TitleBarBottom && Mouse.X >= 0.0 && Mouse.X <= WindowSlot->GetSize().X)
	{
		bDragging = true;
		DragStartMouse = InMouseEvent.GetScreenSpacePosition();
		DragStartPosition = WindowSlot->GetPosition();
		return FReply::Handled().CaptureMouse(TakeWidget());
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

FReply UMT2NativeWindow::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (!bDragging || !HasMouseCapture()) { return Super::NativeOnMouseMove(InGeometry, InMouseEvent); }
	WindowSlot->SetPosition(DragStartPosition + (InMouseEvent.GetScreenSpacePosition() - DragStartMouse) /
		FMath::Max(InGeometry.Scale, UE_SMALL_NUMBER));
	return FReply::Handled();
}

FReply UMT2NativeWindow::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (!bDragging || InMouseEvent.GetEffectingButton() != EKeys::LeftMouseButton) { return Super::NativeOnMouseButtonUp(InGeometry, InMouseEvent); }
	bDragging = false;
	return FReply::Handled().ReleaseMouseCapture();
}
