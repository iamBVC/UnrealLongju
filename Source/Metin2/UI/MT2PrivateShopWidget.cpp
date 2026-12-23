/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "UI/MT2PrivateShopWidget.h"

#include "Audio/MT2SoundPlaybackSubsystem.h"
#include "Blueprint/WidgetTree.h"
#include "Characters/MT2PlayerCharacter.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Config/MT2PathSettings.h"
#include "Engine/LocalPlayer.h"
#include "Engine/Texture2D.h"
#include "Items/DragonSoul/MT2DragonSoulComponent.h"
#include "Items/MT2InventoryComponent.h"
#include "Items/MT2ItemUtils.h"
#include "Player/MT2PlayerController.h"
#include "Player/MT2PlayerState.h"
#include "Sound/SoundBase.h"
#include "Trade/MT2PrivateShopComponent.h"
#include "UI/MT2CursorCarrySubsystem.h"
#include "UI/MT2ItemTooltipWidget.h"
#include "UI/MT2NumberText.h"
#include "UI/MT2UIStyle.h"

#define LOCTEXT_NAMESPACE "MT2PrivateShop"

UMT2PrivateShopWidget::UMT2PrivateShopWidget(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	Title = LOCTEXT("Title", "Private Shop");
	BoardSize = FVector2D(184.0, 354.0);
	StartPosition = FVector2D(-60.0, 0.0);
	TitlePosition = FVector2D(8.0, 8.0);
	TitleTextOffset = 1.0f;
}

UMT2PrivateShopComponent* UMT2PrivateShopWidget::GetShop() const
{
	const auto* Player = Cast<AMT2PlayerCharacter>(GetOwningPlayerPawn());
	return Player ? Player->GetPrivateShop() : nullptr;
}

const TArray<FMT2PrivateShopEntry>& UMT2PrivateShopWidget::GetEntries() const
{
	const UMT2PrivateShopComponent* Shop = GetShop();
	return Mode == EMT2PrivateShopMode::Build || !Shop ? Offers : Shop->GetView().Entries;
}

void UMT2PrivateShopWidget::Say(const FText& Message) const
{
	if (auto* Controller = Cast<AMT2PlayerController>(GetOwningPlayer())) { Controller->AddInfoChatLine(Message.ToString()); }
}

void UMT2PrivateShopWidget::BuildContent()
{
	FMT2UIStyle::PlaceBar3D(*WidgetTree, Window, FVector2D(13.0, 35.0), FVector2D(157.0, 18.0));
	NameText = AddLabel(FVector2D(16.0, 39.0), FVector2D(151.0, 13.0), ETextJustify::Left);
	NameText->SetClipping(EWidgetClipping::ClipToBounds);

	const auto CellPosition = [](int32 Cell)
	{
		return FVector2D(12.0 + Cell % UMT2PrivateShopComponent::Columns * CellSize, 60.0 + Cell / UMT2PrivateShopComponent::Columns * CellSize);
	};
	constexpr int32 CellCount = UMT2PrivateShopComponent::Columns * UMT2PrivateShopComponent::Rows;
	UTexture2D* Atlas = FMT2UIStyle::LoadTexture(UMT2PathSettings::Path(TEXT("UI_PublicAtlas")));
	for (int32 Cell = 0; Cell < CellCount; ++Cell)
	{
		// Slot_Base.sub
		UImage* Base = FMT2UIStyle::AtlasImage(*WidgetTree, Atlas, FMT2AtlasRegion(0.0f, 348.0f, 32.0f, 380.0f));
		Base->SetVisibility(ESlateVisibility::HitTestInvisible);
		FMT2UIStyle::Place(Window, Base, CellPosition(Cell), FVector2D(CellSize));
	}
	for (int32 Cell = 0; Cell < CellCount; ++Cell) { AddCell(CellPosition(Cell)); }
	for (int32 Cell = 0; Cell < CellCount; ++Cell)
	{
		UMT2NumberText* Count = WidgetTree->ConstructWidget<UMT2NumberText>();
		Count->SetVisibility(ESlateVisibility::HitTestInvisible);
		FMT2UIStyle::Place(Window, Count, CellPosition(Cell) + FVector2D(CellSize - 4.0, CellSize - 10.0), FVector2D::ZeroVector,
			FAnchors(0.0f), FVector2D(1.0, 0.0))->SetAutoSize(true);
		CountTexts.Add(Count);
	}
	OpenButton = AddTextButton(LOCTEXT("Open", "OK"), FVector2D(21.0, 321.0));
	OpenButton->OnClicked.AddUniqueDynamic(this, &UMT2PrivateShopWidget::HandleOpenClicked);
	AddTextButton(LOCTEXT("Close", "Close"), FVector2D(104.0, 321.0))
		->OnClicked.AddUniqueDynamic(this, &UMT2PrivateShopWidget::HandleEndClicked);
}

void UMT2PrivateShopWidget::OpenBuilder(const TArray<FMT2PrivateShopPrice>& Prices)
{
	const auto* Player = Cast<AMT2PlayerCharacter>(GetOwningPlayerPawn());
	if (!Player || !Player->GetInventoryComponent()) { return; }
	if (UMT2PrivateShopComponent* Shop = GetShop(); Shop && Shop->IsVisiting()) { Shop->ServerLeave(); }
	Mode = EMT2PrivateShopMode::Build;
	ShopName.Reset();
	Offers.Reset();
	RememberedPrices.Reset();
	for (const FMT2PrivateShopPrice& Price : Prices) { RememberedPrices.Add(Price.Vnum, Price.Price); }
	Player->GetInventoryComponent()->OnInventoryChanged.AddUniqueDynamic(this, &UMT2PrivateShopWidget::Refresh);
	Open();
	Refresh();
	AskName();
}

void UMT2PrivateShopWidget::AskName()
{
	// The shelves appear once the shop has a name.
	Window->SetVisibility(ESlateVisibility::Collapsed);
	AskText(LOCTEXT("AskName", "Name of the private shop."), FString(), [this](const FString& Name)
	{
		ShopName = Name.TrimStartAndEnd().Left(UMT2PrivateShopComponent::MaxSignLength).TrimEnd();
		if (ShopName.IsEmpty()) { AskName(); return; }
		Window->SetVisibility(ESlateVisibility::Visible);
		Refresh();
	}, [this] { Hide(); });
}

void UMT2PrivateShopWidget::ShowView()
{
	const UMT2PrivateShopComponent* Shop = GetShop();
	const AMT2PlayerCharacter* Keeper = Shop ? Shop->GetView().Keeper.Get() : nullptr;
	if (!Keeper)
	{
		if (Mode != EMT2PrivateShopMode::Build) { Hide(); }
		return;
	}
	const EMT2PrivateShopMode NewMode = Keeper == GetOwningPlayerPawn() ? EMT2PrivateShopMode::Keep : EMT2PrivateShopMode::Visit;
	if (!IsOpen() || Mode != NewMode)
	{
		DismissQuestion();
		Mode = NewMode;
		Open();
		Window->SetVisibility(ESlateVisibility::Visible);
	}
	Refresh();
}

void UMT2PrivateShopWidget::Close()
{
	UMT2PrivateShopComponent* Shop = GetShop();
	if (Shop && Mode == EMT2PrivateShopMode::Keep && Shop->GetView().Keeper)
	{
		Ask(LOCTEXT("AskClose", "Do you want to close the private shop?"), [this]
		{
			if (UMT2PrivateShopComponent* OwnShop = GetShop()) { OwnShop->ServerCloseShop(); }
		});
		return;
	}
	if (Shop && Mode == EMT2PrivateShopMode::Visit && IsOpen()) { Shop->ServerLeave(); }
	Hide();
}

void UMT2PrivateShopWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	const UMT2PrivateShopComponent* Shop = GetShop();
	if (!IsOpen() || Mode != EMT2PrivateShopMode::Visit || !Shop) { return; }
	const AActor* Keeper = Shop->GetView().Keeper;
	const FVector Away = Keeper ? Keeper->GetActorLocation() - GetOwningPlayerPawn()->GetActorLocation() : FVector::ZeroVector;
	if (!Keeper || FMath::Max(FMath::Abs(Away.X), FMath::Abs(Away.Y)) > UMT2PrivateShopComponent::ViewDistance) { Close(); }
}

void UMT2PrivateShopWidget::Refresh()
{
	const UMT2PrivateShopComponent* Shop = GetShop();
	const auto* Player = Cast<AMT2PlayerCharacter>(GetOwningPlayerPawn());
	if (!IsOpen() || !Shop) { return; }
	if (Mode == EMT2PrivateShopMode::Build)
	{
		// Whatever was moved, used or sold in the meantime has to be offered again.
		Offers.RemoveAll([Player](const FMT2PrivateShopEntry& Offer)
		{
			const FMT2ItemSlot* Item = Player->GetInventoryComponent()->FindItem(Offer.InventorySlot);
			return !Item || Item->Count != Offer.Item.Count || !MT2ItemUtils::HaveSameInstanceData(*Item, Offer.Item);
		});
	}
	const AMT2PlayerCharacter* Keeper = Shop->GetView().Keeper;
	NameText->SetText(FText::FromString(Mode == EMT2PrivateShopMode::Build ? ShopName
		: Keeper && Keeper->GetPrivateShop() ? Keeper->GetPrivateShop()->GetSign() : FString()));
	OpenButton->SetVisibility(Mode == EMT2PrivateShopMode::Build ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	for (int32 Cell = 0; Cell < GetCellCount(); ++Cell)
	{
		SetCell(Cell, nullptr);
		CountTexts[Cell]->SetText(FText::GetEmpty());
	}
	const auto* Viewer = GetOwningPlayer() ? GetOwningPlayer()->GetPlayerState<AMT2PlayerState>() : nullptr;
	for (const FMT2PrivateShopEntry& Entry : GetEntries())
	{
		const UMT2ItemTemplate* Template = MT2ItemUtils::ResolveTemplate(this, Entry.Item.Vnum);
		if (!Template || Entry.Cell < 0 || Entry.Cell >= GetCellCount()) { continue; }
		const FMT2ItemSlot& Item = Entry.Item;
		SetCell(Entry.Cell, Template->Icon.LoadSynchronous(), Viewer ? UMT2ItemTooltipWidget::Create(GetOwningPlayer(), Template,
			Item.Count, Viewer, Entry.Price, &Item.GetBonuses(), &Item.GetMetinSockets(), Item.GetSkillVnum(),
			Item.GetAutoRecoveryState().RemainingAmount, &Item.GetAccessorySockets(), &Item, Item.Vnum) : nullptr);
		SetCellHeight(Entry.Cell, MT2ItemUtils::GetInventorySize(this, Item.Vnum));
		if (Item.Count > 1) { CountTexts[Entry.Cell]->SetText(FText::AsNumber(Item.Count)); }
	}
}

void UMT2PrivateShopWidget::HandleCellClicked(int32 Cell, bool bRightButton)
{
	const UMT2PrivateShopComponent* Shop = GetShop();
	if (!Shop) { return; }
	const FMT2PrivateShopEntry* Entry = Shop->FindEntryAt(GetEntries(), Cell);
	if (Mode == EMT2PrivateShopMode::Visit)
	{
		if (Entry) { AskToBuy(*Entry); }
		return;
	}
	if (Mode != EMT2PrivateShopMode::Build) { return; }
	auto* Carry = GetOwningLocalPlayer() ? GetOwningLocalPlayer()->GetSubsystem<UMT2CursorCarrySubsystem>() : nullptr;
	if (!Carry || !Carry->IsCarrying())
	{
		if (Entry)
		{
			const int32 TopCell = Entry->Cell;
			Offers.RemoveAll([TopCell](const FMT2PrivateShopEntry& Offer) { return Offer.Cell == TopCell; });
			Refresh();
		}
		return;
	}
	const int32 InventorySlot = Carry->GetCarryPayload();
	const bool bOwnItem = Carry->GetSourceQuickSlot() == INDEX_NONE && (Carry->GetCarryKind() == EMT2CarryKind::InventoryItem ||
		(Carry->GetCarryKind() == EMT2CarryKind::DragonSoul && UMT2DragonSoulComponent::IsBagSlot(InventorySlot)));
	if (Entry || !bOwnItem) { return; }
	Carry->EndCarry();
	AskPrice(Cell, InventorySlot);
}

void UMT2PrivateShopWidget::AskPrice(int32 Cell, int32 InventorySlot)
{
	const UMT2PrivateShopComponent* Shop = GetShop();
	if (!Shop->CanOffer(InventorySlot))
	{
		Say(LOCTEXT("NotForSale", "You cannot sell this item in a private shop."));
		return;
	}
	const FMT2ItemSlot& Item = *Cast<AMT2PlayerCharacter>(GetOwningPlayerPawn())->GetInventoryComponent()->FindItem(InventorySlot);
	const int64* Remembered = RememberedPrices.Find(Item.Vnum);
	AskText(LOCTEXT("AskPrice", "Price"), Remembered ? LexToString(*Remembered * Item.Count) : FString(),
		[this, Cell, InventorySlot](const FString& PriceText) { AddOwnItem(Cell, InventorySlot, PriceText); });
}

void UMT2PrivateShopWidget::AddOwnItem(int32 Cell, int32 InventorySlot, const FString& PriceText)
{
	const UMT2PrivateShopComponent* Shop = GetShop();
	const auto* Player = Cast<AMT2PlayerCharacter>(GetOwningPlayerPawn());
	const FMT2ItemSlot* Item = Player ? Player->GetInventoryComponent()->FindItem(InventorySlot) : nullptr;
	const FString Digits = PriceText.TrimStartAndEnd();
	const int64 Price = Digits.IsNumeric() && Digits.Len() <= 10 ? FCString::Atoi64(*Digits) : 0;
	if (!Shop || !Item || Price <= 0 || Price > UMT2PrivateShopComponent::MaxPrice || !Shop->FitsAt(Offers, Cell, Item->Vnum) ||
		Offers.ContainsByPredicate([InventorySlot](const FMT2PrivateShopEntry& Offer) { return Offer.InventorySlot == InventorySlot; }))
	{
		return;
	}
	FMT2PrivateShopEntry& Offer = Offers.AddDefaulted_GetRef();
	Offer.Cell = Cell;
	Offer.InventorySlot = InventorySlot;
	Offer.Price = Price;
	Offer.Item = *Item;
	RememberedPrices.Add(Item->Vnum, Price / FMath::Max(Item->Count, 1));
	Refresh();
}

void UMT2PrivateShopWidget::AskToBuy(const FMT2PrivateShopEntry& Entry)
{
	const FText Name = MT2ItemUtils::GetDisplayName(MT2ItemUtils::ResolveTemplate(this, Entry.Item.Vnum), Entry.Item.Vnum);
	const FText Price = FText::Format(LOCTEXT("Yang", "{0} Yang"), FText::AsNumber(Entry.Price));
	Ask(Entry.Item.Count > 1
		? FText::Format(LOCTEXT("AskBuyMany", "Do you want to buy {0} {1} for {2}?"), FText::AsNumber(Entry.Item.Count), Name, Price)
		: FText::Format(LOCTEXT("AskBuy", "Do you want to buy {0} for {1}?"), Name, Price), [this, Cell = Entry.Cell]
	{
		if (UMT2PrivateShopComponent* Shop = GetShop())
		{
			Shop->ServerBuy(Cell);
			UMT2SoundPlaybackSubsystem::PlayExclusive2D(this, LoadObject<USoundBase>(nullptr, UMT2PathSettings::Path(TEXT("sound_ui_money"))));
		}
	});
}

void UMT2PrivateShopWidget::HandleOpenClicked()
{
	if (UMT2PrivateShopComponent* Shop = GetShop(); Shop && !Offers.IsEmpty())
	{
		// First, because the open shop comes back to this window.
		Hide();
		Shop->ServerOpenShop(ShopName, Offers);
	}
}

#undef LOCTEXT_NAMESPACE
