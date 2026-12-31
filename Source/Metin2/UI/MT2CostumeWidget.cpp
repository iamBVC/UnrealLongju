/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/


#include "UI/MT2CostumeWidget.h"

#include "Characters/MT2PlayerCharacter.h"
#include "Items/MT2InventoryComponent.h"
#include "Items/Types/MT2ItemFlags.h"
#include "UI/MT2InventoryWidget.h"

namespace
{
	constexpr int32 HairCell = 2;
	constexpr int32 BodyPosition = static_cast<int32>(EMT2ItemWearFlag::CostumeBody);
	constexpr int32 HairPosition = static_cast<int32>(EMT2ItemWearFlag::CostumeHair);
}

void UMT2CostumeWidget::SetInventory(UMT2InventoryWidget* InInventory)
{
	Inventory = InInventory;
}

void UMT2CostumeWidget::Open()
{
	Super::Open();
	RefreshCostumes();
}

void UMT2CostumeWidget::RefreshCostumes()
{
	const auto* Player = Cast<AMT2PlayerCharacter>(GetOwningPlayerPawn());
	if (!Player) { return; }
	const TArray<FMT2ItemSlot>& Worn = Player->GetInventoryComponent()->GetEquipment();
	for (int32 Cell = 0; Cell < GetSlotCount(); ++Cell) { SetCell(Cell, nullptr); }
	if (Worn.IsValidIndex(BodyPosition)) { ShowItem(0, Worn[BodyPosition]); }
	if (Worn.IsValidIndex(HairPosition)) { ShowItem(HairCell, Worn[HairPosition]); }
}

void UMT2CostumeWidget::HandleCellClicked(int32 Cell, bool bRightButton)
{
	if (Inventory.IsValid()) { Inventory->ClickEquipment(Cell < HairCell ? BodyPosition : HairPosition, bRightButton); }
}
