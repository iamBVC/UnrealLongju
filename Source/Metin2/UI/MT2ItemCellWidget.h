/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "CoreMinimal.h"
#include "UI/MT2UserWidget.h"
#include "MT2ItemCellWidget.generated.h"

class UImage;
class UMT2ItemTemplate;

// Picture of an item on as many slots as it takes in the inventory, one to three.
UCLASS(Abstract)
class METIN2_API UMT2ItemCellWidget : public UMT2UserWidget
{
	GENERATED_BODY()

public:
	void SetItem(const UMT2ItemTemplate* Template);

private:
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UImage> IconImage;
	// Only shown under taller items.
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UImage> SecondSlotImage;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UImage> ThirdSlotImage;
};
