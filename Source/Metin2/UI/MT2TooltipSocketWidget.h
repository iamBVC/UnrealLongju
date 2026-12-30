/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "Blueprint/UserWidget.h"
#include "CoreMinimal.h"
#include "MT2TooltipSocketWidget.generated.h"

class UImage;
class UTextBlock;
class UTexture2D;
class UWidget;

// One socket in the tooltip of an item: a Metin stone, a mineral of an accessory, or nothing yet.
UCLASS(Abstract)
class METIN2_API UMT2TooltipSocketWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// Lines without text are left out.
	void SetSocket(bool bGold, UTexture2D* Icon, const FString& Name, const FString& Bonuses, const FString& Penalties, const FString& Remaining);

private:
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UWidget> SilverFrame;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UWidget> GoldFrame;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UImage> IconImage;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UTextBlock> NameText;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UTextBlock> BonusText;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UTextBlock> PenaltyText;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UTextBlock> RemainingText;
};
