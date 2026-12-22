/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "CoreMinimal.h"
#include "Trade/MT2PrivateShopTypes.h"
#include "UI/MT2NativeWindow.h"
#include "MT2PrivateShopWidget.generated.h"

class UMT2PrivateShopComponent;

enum class EMT2PrivateShopMode : uint8
{
	Build,	// Putting the own shop together.
	Keep,	// The own shop is open.
	Visit	// Somebody else's shop.
};

// The original private shop window in its three uses.
UCLASS()
class METIN2_API UMT2PrivateShopWidget : public UMT2NativeWindow
{
	GENERATED_BODY()

public:
	UMT2PrivateShopWidget(const FObjectInitializer& ObjectInitializer);

	// Asks for the name of the shop, then shows the empty shelves. Prices are per piece.
	void OpenBuilder(const TArray<FMT2PrivateShopPrice>& Prices);
	// Follows UMT2PrivateShopComponent::GetView.
	void ShowView();
	virtual void Close() override;

protected:
	virtual void BuildContent() override;
	virtual void HandleCellClicked(int32 Cell, bool bRightButton) override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	UFUNCTION() void Refresh();
	UFUNCTION() void HandleOpenClicked();
	UFUNCTION() void HandleEndClicked() { Close(); }

	void AskName();
	void AskPrice(int32 Cell, int32 InventorySlot);
	void AskToBuy(const FMT2PrivateShopEntry& Entry);
	void AddOwnItem(int32 Cell, int32 InventorySlot, const FString& PriceText);
	void Hide() { Super::Close(); }
	void Say(const FText& Message) const;
	UMT2PrivateShopComponent* GetShop() const;
	const TArray<FMT2PrivateShopEntry>& GetEntries() const;

	EMT2PrivateShopMode Mode = EMT2PrivateShopMode::Build;
	FString ShopName;
	TMap<int32, int64> RememberedPrices;
	UPROPERTY(Transient)
	TArray<FMT2PrivateShopEntry> Offers;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> NameText;
	UPROPERTY(Transient)
	TObjectPtr<UButton> OpenButton;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> CountTexts;
};
