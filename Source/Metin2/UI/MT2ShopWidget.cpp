/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "UI/MT2ShopWidget.h"

#include "Audio/MT2SoundPlaybackSubsystem.h"
#include "Characters/MT2PlayerCharacter.h"
#include "Components/Button.h"
#include "Core/MT2VnumRegistrySubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Items/MT2ItemTemplate.h"
#include "Npcs/MT2Npc.h"
#include "Npcs/MT2NpcInteractionComponent.h"
#include "Npcs/MT2NpcShopComponent.h"
#include "Player/MT2PlayerState.h"
#include "Sound/SoundBase.h"
#include "UI/MT2ItemTooltipWidget.h"
#include "UI/MT2QuestionWidget.h"
#include "UI/MT2UIStyle.h"

void UMT2ShopWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuyModeButton->OnClicked.AddUniqueDynamic(this, &UMT2ShopWidget::HandleBuyModeClicked);
	SellModeButton->OnClicked.AddUniqueDynamic(this, &UMT2ShopWidget::HandleSellModeClicked);
}

void UMT2ShopWidget::OpenShop(AMT2Npc* Npc)
{
	const bool bWasOpen = IsOpen();
	ShopNpc = Npc;
	QuestionWidget->Dismiss();
	SetShopMode(EMT2ShopMode::Buy);
	RefreshEntries();
	Open();
	if (!bWasOpen)
	{
		if (AMT2PlayerCharacter* Player = Cast<AMT2PlayerCharacter>(GetOwningPlayerPawn()))
		{
			Player->SetInteractionUIOpen(true);
		}
	}
}

void UMT2ShopWidget::Close()
{
	const bool bWasOpen = IsOpen();
	ShopNpc.Reset();
	Super::Close();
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
	if (!IsOpen())
	{
		return;
	}
	const AMT2Npc* Npc = ShopNpc.Get();
	const APawn* Player = GetOwningPlayerPawn();
	if (!Npc || !Player)
	{
		Close();
		return;
	}
	const float MaxRange = (Npc->GetInteractionComponent()
		? Npc->GetInteractionComponent()->GetInteractionRange() : 250.0f) * 2.0f;
	if (FVector::Dist2D(Npc->GetActorLocation(), Player->GetActorLocation()) > MaxRange)
	{
		Close();
	}
}

void UMT2ShopWidget::SetShopMode(EMT2ShopMode Mode)
{
	ShopMode = Mode;
	HoldButton(BuyModeButton, ShopMode == EMT2ShopMode::Buy);
	HoldButton(SellModeButton, ShopMode == EMT2ShopMode::Sell);
}

void UMT2ShopWidget::RefreshEntries()
{
	const AMT2Npc* Npc = ShopNpc.Get();
	const UMT2NpcShopComponent* Shop = Npc ? Npc->GetShopComponent() : nullptr;
	if (!Shop)
	{
		return;
	}
	UGameInstance* GameInstance = GetGameInstance();
	UMT2VnumRegistrySubsystem* Registry = GameInstance
		? GameInstance->GetSubsystem<UMT2VnumRegistrySubsystem>() : nullptr;
	const TArray<FMT2ShopEntry>& Entries = Shop->GetShopEntries();
	const AMT2PlayerState* Viewer = GetOwningPlayer()
		? GetOwningPlayer()->GetPlayerState<AMT2PlayerState>() : nullptr;
	const int32 CellCount = GetSlotCount();

	CellToEntry.Init(INDEX_NONE, CellCount);
	TArray<bool> Occupied;
	Occupied.Init(false, CellCount);
	for (int32 Cell = 0; Cell < CellCount; ++Cell) { SetCell(Cell, nullptr); }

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
		SetCell(TopCell, Icon, Icon && Viewer ? UMT2ItemTooltipWidget::Create(
			GetOwningPlayer(), Template, Entry.Count, Viewer, Shop->GetEntryPrice(EntryIndex)) : nullptr,
			FLinearColor::White, Entry.Count, SizeCells);
	}
}

void UMT2ShopWidget::HandleCellClicked(int32 Cell, bool bRightButton)
{
	// Right-click buys, but only in Buy mode (Sell mode acts on the inventory).
	AMT2Npc* Npc = ShopNpc.Get();
	AMT2PlayerCharacter* Player = Cast<AMT2PlayerCharacter>(GetOwningPlayerPawn());
	if (bRightButton && ShopMode == EMT2ShopMode::Buy && Npc && Player &&
		CellToEntry.IsValidIndex(Cell) && CellToEntry[Cell] != INDEX_NONE)
	{
		Player->ServerShopBuy(Npc, CellToEntry[Cell], 1);
		PlayTransactionSound();
	}
}

void UMT2ShopWidget::RequestSellFromInventory(int32 InventorySlot, int32 Vnum, int32 Count)
{
	if (!IsOpen() || ShopMode != EMT2ShopMode::Sell)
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

	const int32 Amount = FMath::Max(Count, 1);
	const FString Goods = Amount > 1 ? FString::Printf(TEXT("%s %d"), *Name, Amount) : Name;
	QuestionWidget->Ask(FText::FromString(FString::Printf(
		TEXT("Do you want to sell %s for %s?"), *Goods, *FMT2UIStyle::Money(Payout).ToString())),
		[this, InventorySlot, Amount]
	{
		AMT2Npc* Npc = ShopNpc.Get();
		AMT2PlayerCharacter* Player = Cast<AMT2PlayerCharacter>(GetOwningPlayerPawn());
		if (Npc && Player)
		{
			Player->ServerShopSell(Npc, InventorySlot, Amount);
			PlayTransactionSound();
		}
	});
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
	QuestionWidget->Dismiss();
	SetShopMode(EMT2ShopMode::Buy);
}
