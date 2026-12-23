/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "UI/MT2ShopWidget.h"

#include "UI/MT2NumberText.h"
#include "Config/MT2PathSettings.h"
#include "Audio/MT2SoundPlaybackSubsystem.h"

#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

#include "Blueprint/WidgetTree.h"
#include "Characters/MT2PlayerCharacter.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Core/MT2VnumRegistrySubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "InputCoreTypes.h"
#include "Items/MT2ItemTemplate.h"
#include "Npcs/MT2Npc.h"
#include "Npcs/MT2NpcInteractionComponent.h"
#include "Npcs/MT2NpcShopComponent.h"
#include "Player/MT2PlayerState.h"
#include "UI/MT2AtlasImage.h"
#include "UI/MT2BoardWidget.h"
#include "UI/MT2ItemTooltipWidget.h"
#include "UI/MT2TitleBarWidget.h"
#include "UI/MT2UIStyle.h"

namespace
{
	const FMT2AtlasRegion ShopSlotBaseRegion(0.0f, 348.0f, 32.0f, 380.0f);
	constexpr float ShopCellSize = 32.0f;
	// uiscript/shopdialog.py with the two buttons.
	const FVector2D ShopSize(184.0, 358.0);
	const FVector2D ShopGrid(12.0, 34.0);
}

TSharedRef<SWidget> UMT2ShopWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("ShopRoot"));
		// Only the board (and its children) is interactive; empty screen area lets clicks fall
		// through to the inventory and other windows behind the shop.
		RootCanvas->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		WidgetTree->RootWidget = RootCanvas;

		UTexture2D* PublicTexture = FMT2UIStyle::LoadTexture(UMT2PathSettings::Path(TEXT("UI_PublicAtlas")));
		UCanvasPanel* Inner = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("ShopInner"));
		// uiShop.py: beside the inventory, near the upper side of the screen.
		BoardSlot = FMT2UIStyle::Place(RootCanvas, Inner, FVector2D(-400.0, 10.0), ShopSize, FAnchors(1.0f, 0.0f));
		if (UWidget* Board = FMT2UIStyle::Board(*WidgetTree))
		{
			FMT2UIStyle::Place(Inner, Board, FVector2D::ZeroVector, ShopSize);
		}
		if (UMT2TitleBarWidget* TitleBar = FMT2UIStyle::TitleBar(*WidgetTree, NSLOCTEXT("MT2Shop", "Title", "Shop")))
		{
			TitleBar->OnCloseClicked.AddUniqueDynamic(this, &UMT2ShopWidget::HandleCloseClicked);
			FMT2UIStyle::Place(Inner, TitleBar, FVector2D(8.0, 8.0), FVector2D(169.0, 23.0));
		}

		// Item grid.
		for (int32 Index = 0; Index < Columns * Rows; ++Index)
		{
			const FVector2D CellPos = ShopGrid + FVector2D(Index % Columns, Index / Columns) * ShopCellSize;
			UImage* Background = FMT2UIStyle::AtlasImage(*WidgetTree, PublicTexture, ShopSlotBaseRegion);
			// Never hit-testable: only the item icons carry hover/tooltips, so a tall item's icon is
			// hoverable over its whole height instead of just its top cell.
			Background->SetVisibility(ESlateVisibility::HitTestInvisible);
			FMT2UIStyle::Place(Inner, Background, CellPos, FVector2D(ShopCellSize));

			// Visible (hit-testable) so hovering the ICON - not the empty slot - shows the tooltip.
			// UImage doesn't handle mouse buttons, so clicks still bubble up to this widget.
			UImage* Icon = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
			Icon->SetVisibility(ESlateVisibility::Hidden);
			FMT2UIStyle::Place(Inner, Icon, CellPos, FVector2D(ShopCellSize))->SetZOrder(10);
			SlotIcons.Add(Icon);

			UMT2NumberText* Count = WidgetTree->ConstructWidget<UMT2NumberText>();
			Count->SetVisibility(ESlateVisibility::HitTestInvisible);
			UCanvasPanelSlot* CountSlot = FMT2UIStyle::Place(Inner, Count,
				CellPos + FVector2D(ShopCellSize - 4.0, ShopCellSize - 10.0), FVector2D::ZeroVector, FAnchors(0.0f), FVector2D(1.0, 0.0));
			CountSlot->SetAutoSize(true);
			CountSlot->SetZOrder(11);
			SlotCounts.Add(Count);
		}

		BuyModeButton = FMT2UIStyle::MiddleButton(*WidgetTree, FText::FromString(TEXT("Buy")));
		BuyModeButton->OnClicked.AddUniqueDynamic(this, &UMT2ShopWidget::HandleBuyModeClicked);
		FMT2UIStyle::Place(Inner, BuyModeButton, FVector2D(21.0, 325.0), FVector2D(61.0, 21.0));
		SellModeButton = FMT2UIStyle::MiddleButton(*WidgetTree, FText::FromString(TEXT("Sell")));
		SellModeButton->OnClicked.AddUniqueDynamic(this, &UMT2ShopWidget::HandleSellModeClicked);
		FMT2UIStyle::Place(Inner, SellModeButton, FVector2D(104.0, 325.0), FVector2D(61.0, 21.0));

		// Shown when a sale is requested.
		const FMT2Question Question = FMT2UIStyle::Question(*WidgetTree, RootCanvas);
		SellConfirmPanel = Question.Panel;
		SellConfirmText = Question.Message;
		Question.Yes->OnClicked.AddUniqueDynamic(this, &UMT2ShopWidget::HandleSellConfirmYes);
		Question.No->OnClicked.AddUniqueDynamic(this, &UMT2ShopWidget::HandleSellConfirmNo);

		SetVisibility(ESlateVisibility::Collapsed);
		SetIsFocusable(true);
	}
	return Super::RebuildWidget();
}

void UMT2ShopWidget::OpenShop(AMT2Npc* Npc)
{
	TakeWidget();
	const bool bWasOpen = IsShopOpen();
	ShopNpc = Npc;
	ShopMode = EMT2ShopMode::Buy;
	SetSellConfirmVisible(false);
	RefreshModeButtons();
	RefreshEntries();
	// SelfHitTestInvisible, not Visible: this widget spans the whole viewport, so making it
	// hit-testable would swallow every click before it reached the inventory/HUD behind it. Only
	// its children (the board and its contents) take input; clicks elsewhere fall through.
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	if (!bWasOpen)
	{
		if (AMT2PlayerCharacter* Player = Cast<AMT2PlayerCharacter>(GetOwningPlayerPawn()))
		{
			Player->SetInteractionUIOpen(true);
		}
	}
}

void UMT2ShopWidget::CloseShop()
{
	const bool bWasOpen = IsShopOpen();
	ShopNpc.Reset();
	SetSellConfirmVisible(false);
	SetVisibility(ESlateVisibility::Collapsed);
	if (bWasOpen)
	{
		if (AMT2PlayerCharacter* Player = Cast<AMT2PlayerCharacter>(GetOwningPlayerPawn()))
		{
			Player->SetInteractionUIOpen(false);
		}
	}
}

void UMT2ShopWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (!IsShopOpen())
	{
		return;
	}
	const AMT2Npc* Npc = ShopNpc.Get();
	const APawn* Player = GetOwningPlayerPawn();
	if (!Npc || !Player)
	{
		CloseShop();
		return;
	}
	const float MaxRange = (Npc->GetInteractionComponent()
		? Npc->GetInteractionComponent()->GetInteractionRange() : 250.0f) * 2.0f;
	if (FVector::Dist2D(Npc->GetActorLocation(), Player->GetActorLocation()) > MaxRange)
	{
		CloseShop();
	}
}

void UMT2ShopWidget::RefreshModeButtons()
{
	FMT2UIStyle::HoldButton(BuyModeButton, ShopMode == EMT2ShopMode::Buy);
	FMT2UIStyle::HoldButton(SellModeButton, ShopMode == EMT2ShopMode::Sell);
}

void UMT2ShopWidget::RefreshEntries()
{
	const AMT2Npc* Npc = ShopNpc.Get();
	const UMT2NpcShopComponent* Shop = Npc ? Npc->GetShopComponent() : nullptr;
	if (!Shop || SlotIcons.IsEmpty())
	{
		return;
	}
	UGameInstance* GameInstance = GetGameInstance();
	UMT2VnumRegistrySubsystem* Registry = GameInstance
		? GameInstance->GetSubsystem<UMT2VnumRegistrySubsystem>() : nullptr;
	const TArray<FMT2ShopEntry>& Entries = Shop->GetShopEntries();
	const AMT2PlayerState* Viewer = GetOwningPlayer()
		? GetOwningPlayer()->GetPlayerState<AMT2PlayerState>() : nullptr;
	const int32 CellCount = SlotIcons.Num();

	CellToEntry.Init(INDEX_NONE, CellCount);
	TArray<bool> Occupied;
	Occupied.Init(false, CellCount);
	for (int32 Cell = 0; Cell < CellCount; ++Cell)
	{
		SlotIcons[Cell]->SetVisibility(ESlateVisibility::Hidden);
		SlotIcons[Cell]->SetToolTip(nullptr);
		SlotCounts[Cell]->SetText(FText::GetEmpty());
		// Reset to a single cell; a taller item below would otherwise leave a stale hover area.
		if (UCanvasPanelSlot* IconSlot = Cast<UCanvasPanelSlot>(SlotIcons[Cell]->Slot))
		{
			IconSlot->SetSize(FVector2D(ShopCellSize));
		}
	}

	for (int32 EntryIndex = 0; EntryIndex < Entries.Num(); ++EntryIndex)
	{
		const FMT2ShopEntry& Entry = Entries[EntryIndex];
		const TSubclassOf<UMT2ItemTemplate> TemplateClass = Registry
			? Registry->ResolveItemTemplateClass(Entry.ItemVnum) : nullptr;
		const UMT2ItemTemplate* Template = TemplateClass.GetDefaultObject();
		const int32 SizeCells = Template ? FMath::Clamp(Template->InventorySize, 1, Rows) : 1;

		int32 TopCell = INDEX_NONE;
		for (int32 Cell = 0; Cell < CellCount; ++Cell)
		{
			if (Occupied[Cell] || Cell / Columns + SizeCells > Rows)
			{
				continue;
			}
			bool bFits = true;
			for (int32 Below = 1; Below < SizeCells; ++Below)
			{
				if (Occupied[Cell + Below * Columns]) { bFits = false; break; }
			}
			if (bFits) { TopCell = Cell; break; }
		}
		if (TopCell == INDEX_NONE)
		{
			break;
		}

		for (int32 Below = 0; Below < SizeCells; ++Below)
		{
			const int32 Cell = TopCell + Below * Columns;
			Occupied[Cell] = true;
			CellToEntry[Cell] = EntryIndex;
		}

		UTexture2D* Icon = Template ? Template->Icon.LoadSynchronous() : nullptr;
		SlotIcons[TopCell]->SetBrushFromTexture(Icon, true);
		// Hovering the icon itself (which spans the item's real height) shows the tooltip.
		SlotIcons[TopCell]->SetVisibility(Icon ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
		if (Icon && Template && Viewer)
		{
			SlotIcons[TopCell]->SetToolTip(UMT2ItemTooltipWidget::Create(
				GetOwningPlayer(), Template, Entry.Count, Viewer, Shop->GetEntryPrice(EntryIndex)));
		}
		if (UCanvasPanelSlot* IconSlot = Cast<UCanvasPanelSlot>(SlotIcons[TopCell]->Slot))
		{
			IconSlot->SetSize(FVector2D(ShopCellSize, ShopCellSize * SizeCells));
		}
		SlotCounts[TopCell]->SetText(Entry.Count > 1 ? FText::FromString(FString::FromInt(Entry.Count)) : FText::GetEmpty());
	}
}

int32 UMT2ShopWidget::FindHoveredEntry() const
{
	// Only the item icons are hit-testable; a multi-cell icon covers its whole item.
	for (int32 Cell = 0; Cell < SlotIcons.Num(); ++Cell)
	{
		if (SlotIcons[Cell] && SlotIcons[Cell]->IsHovered() && CellToEntry.IsValidIndex(Cell))
		{
			return CellToEntry[Cell];
		}
	}
	return INDEX_NONE;
}

void UMT2ShopWidget::RequestSellFromInventory(int32 InventorySlot, int32 Vnum, int32 Count)
{
	if (!IsShopOpen() || ShopMode != EMT2ShopMode::Sell)
	{
		return;
	}
	UGameInstance* GameInstance = GetGameInstance();
	UMT2VnumRegistrySubsystem* Registry = GameInstance
		? GameInstance->GetSubsystem<UMT2VnumRegistrySubsystem>() : nullptr;
	const TSubclassOf<UMT2ItemTemplate> TemplateClass = Registry
		? Registry->ResolveItemTemplateClass(Vnum) : nullptr;
	const UMT2ItemTemplate* Template = TemplateClass.GetDefaultObject();
	const FString Name = Template ? (Template->DisplayName.IsEmpty()
		? Template->InternalName : Template->DisplayName.ToString()) : FString::FromInt(Vnum);
	// Same formula the server pays out with, so the confirmation never lies.
	const int64 Payout = UMT2NpcShopComponent::CalculateSellPayout(Template, Count);

	PendingSellSlot = InventorySlot;
	PendingSellCount = FMath::Max(Count, 1);
	if (SellConfirmText)
	{
		const FString Goods = PendingSellCount > 1 ? FString::Printf(TEXT("%s %d"), *Name, PendingSellCount) : Name;
		SellConfirmText->SetText(FText::FromString(FString::Printf(
			TEXT("Do you want to sell %s for %s?"), *Goods, *FMT2UIStyle::Money(Payout).ToString())));
	}
	SetSellConfirmVisible(true);
}

void UMT2ShopWidget::SetSellConfirmVisible(bool bVisible)
{
	if (SellConfirmPanel)
	{
		SellConfirmPanel->SetVisibility(bVisible ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (!bVisible)
	{
		PendingSellSlot = INDEX_NONE;
		PendingSellCount = 0;
	}
}

void UMT2ShopWidget::HandleSellConfirmYes()
{
	AMT2Npc* Npc = ShopNpc.Get();
	AMT2PlayerCharacter* Player = Cast<AMT2PlayerCharacter>(GetOwningPlayerPawn());
	if (Npc && Player && PendingSellSlot != INDEX_NONE)
	{
		Player->ServerShopSell(Npc, PendingSellSlot, PendingSellCount);
		PlayTransactionSound();
	}
	SetSellConfirmVisible(false);
}

void UMT2ShopWidget::HandleSellConfirmNo()
{
	SetSellConfirmVisible(false);
}

void UMT2ShopWidget::PlayTransactionSound()
{
	// uishop.py plays sound/ui/money.wav on both buy and sell.
	if (USoundBase* Sound = TransactionSound.LoadSynchronous())
	{
		UMT2SoundPlaybackSubsystem::PlayExclusive2D(this, Sound);
	}
}

void UMT2ShopWidget::HandleBuyModeClicked()
{
	ShopMode = EMT2ShopMode::Buy;
	SetSellConfirmVisible(false);
	RefreshModeButtons();
}

void UMT2ShopWidget::HandleSellModeClicked()
{
	ShopMode = EMT2ShopMode::Sell;
	RefreshModeButtons();
}

void UMT2ShopWidget::HandleCloseClicked()
{
	CloseShop();
}

FReply UMT2ShopWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// Right-click buys the hovered item, but only in Buy mode (Sell mode acts on the inventory).
	if (InMouseEvent.GetEffectingButton() == EKeys::RightMouseButton && ShopMode == EMT2ShopMode::Buy)
	{
		AMT2Npc* Npc = ShopNpc.Get();
		AMT2PlayerCharacter* Player = Cast<AMT2PlayerCharacter>(GetOwningPlayerPawn());
		const int32 Entry = FindHoveredEntry();
		if (Npc && Player && Entry != INDEX_NONE)
		{
			Player->ServerShopBuy(Npc, Entry, 1);
			PlayTransactionSound();
			return FReply::Handled();
		}
	}

	// Left-click on the title bar starts dragging the window.
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton && BoardSlot)
	{
		// The board hangs from the upper right corner of the screen.
		const FVector2D Local = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());
		const FVector2D BoardTopLeft = FVector2D(InGeometry.GetLocalSize().X, 0.0) + BoardSlot->GetPosition();
		const FVector2D InBoard = Local - BoardTopLeft;
		if (InBoard.X >= 0 && InBoard.X <= BoardSlot->GetSize().X && InBoard.Y >= 0 && InBoard.Y <= TitleBarBottom)
		{
			bDragging = true;
			DragStartMouse = InMouseEvent.GetScreenSpacePosition();
			DragStartBoardPos = BoardSlot->GetPosition();
			return FReply::Handled().CaptureMouse(TakeWidget());
		}
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

FReply UMT2ShopWidget::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (bDragging && HasMouseCapture() && BoardSlot)
	{
		const float Scale = FMath::Max(InGeometry.Scale, UE_SMALL_NUMBER);
		BoardSlot->SetPosition(DragStartBoardPos +
			(InMouseEvent.GetScreenSpacePosition() - DragStartMouse) / Scale);
		return FReply::Handled();
	}
	return Super::NativeOnMouseMove(InGeometry, InMouseEvent);
}

FReply UMT2ShopWidget::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (bDragging && InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		bDragging = false;
		return FReply::Handled().ReleaseMouseCapture();
	}
	return Super::NativeOnMouseButtonUp(InGeometry, InMouseEvent);
}

FReply UMT2ShopWidget::NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Escape && IsShopOpen())
	{
		if (SellConfirmPanel && SellConfirmPanel->GetVisibility() == ESlateVisibility::Visible)
		{
			SetSellConfirmVisible(false);
		}
		else
		{
			CloseShop();
		}
		return FReply::Handled();
	}
	return Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
}
