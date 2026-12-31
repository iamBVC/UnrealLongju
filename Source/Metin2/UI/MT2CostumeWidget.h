/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/


#pragma once

#include "CoreMinimal.h"
#include "UI/MT2WindowWidget.h"
#include "MT2CostumeWidget.generated.h"

class UMT2InventoryWidget;

// The original costume window, a part of the inventory: Slot00 and Slot01 hold the outfit, Slot02 the hairstyle.
UCLASS(Abstract)
class METIN2_API UMT2CostumeWidget : public UMT2WindowWidget
{
	GENERATED_BODY()

public:
	void SetInventory(UMT2InventoryWidget* InInventory);
	virtual void Open() override;
	void RefreshCostumes();

protected:
	virtual int32 GetSlotCount() const override { return 3; }
	virtual int32 GetSlotColumns() const override { return 1; }
	virtual void HandleCellClicked(int32 Cell, bool bRightButton) override;

private:
	TWeakObjectPtr<UMT2InventoryWidget> Inventory;
};
