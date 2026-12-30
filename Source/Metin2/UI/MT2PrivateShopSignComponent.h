/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "Components/WidgetComponent.h"
#include "CoreMinimal.h"
#include "UI/MT2UserWidget.h"
#include "MT2PrivateShopSignComponent.generated.h"

class UTextBlock;

// The board with the name of a private shop. A click on it visits the shop.
UCLASS(Abstract)
class METIN2_API UMT2PrivateShopSignWidget : public UMT2UserWidget
{
	GENERATED_BODY()

public:
	void SetSign(const FString& Sign);
	TWeakObjectPtr<AActor> Shopkeeper;

protected:
	virtual void NativeOnInitialized() override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

private:
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UTextBlock> SignText;
};

// Local decoration of a player whose shop is open; created by UMT2PrivateShopComponent.
UCLASS()
class METIN2_API UMT2PrivateShopSignComponent : public UWidgetComponent
{
	GENERATED_BODY()

public:
	UMT2PrivateShopSignComponent();
	// Empty takes the board down.
	void SetSign(const FString& Sign);
};
