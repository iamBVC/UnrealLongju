/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "CoreMinimal.h"
#include "Config/MT2PathSettings.h"
#include "UI/MT2WindowWidget.h"
#include "MT2ShopWidget.generated.h"

class AMT2Npc;
class UButton;
class USoundBase;

UENUM()
enum class EMT2ShopMode : uint8
{
	Buy,
	Sell
};

// The old shop window: the NPC's stock. A Buy/Sell mode toggle drives what right-click does - in Buy mode
// right-clicking a shop item buys it; in Sell mode right-clicking an inventory item sells it (after a question).
UCLASS(Abstract)
class METIN2_API UMT2ShopWidget : public UMT2WindowWidget
{
	GENERATED_BODY()

public:
	static constexpr int32 Columns = 5;
	static constexpr int32 Rows = 8;

	void OpenShop(AMT2Npc* Npc);
	void CloseShop() { Close(); }
	virtual void Close() override;

	bool IsShopOpen() const { return IsOpen(); }
	EMT2ShopMode GetShopMode() const { return ShopMode; }

	// Inventory right-click while in Sell mode routes here: asks before selling.
	void RequestSellFromInventory(int32 InventorySlot, int32 Vnum, int32 Count);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual int32 GetSlotCount() const override { return Columns * Rows; }
	virtual int32 GetSlotColumns() const override { return Columns; }
	virtual void HandleCellClicked(int32 Cell, bool bRightButton) override;

private:
	// The old client's buy/sell "money" sound (uishop.py OnSellItem / OnBuyItem).
	UPROPERTY(EditDefaultsOnly, Category = "UI|Sound")
	TSoftObjectPtr<USoundBase> TransactionSound =
		TSoftObjectPtr<USoundBase>(FSoftObjectPath(UMT2PathSettings::Path(TEXT("sound_ui_money"))));

	void PlayTransactionSound();
	void SetShopMode(EMT2ShopMode Mode);
	void RefreshEntries();

	UFUNCTION() void HandleBuyModeClicked();
	UFUNCTION() void HandleSellModeClicked() { SetShopMode(EMT2ShopMode::Sell); }

	UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> BuyModeButton;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> SellModeButton;

	TWeakObjectPtr<AMT2Npc> ShopNpc;
	EMT2ShopMode ShopMode = EMT2ShopMode::Buy;
	TArray<int32> CellToEntry;
};
