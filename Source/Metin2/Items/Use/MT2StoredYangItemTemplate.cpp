/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "Items/Use/MT2StoredYangItemTemplate.h"
#include "Characters/MT2PlayerCharacter.h"
#include "Items/MT2InventoryComponent.h"
#include "Items/MT2ItemUtils.h"
#include "Player/MT2PlayerState.h"

EMT2ItemUseExecution UMT2StoredYangItemTemplate::ExecuteUse(
	AMT2PlayerCharacter& Character, UMT2InventoryComponent& Inventory, int32 InventorySlot) const
{
	AMT2PlayerState* State = Character.GetPlayerState<AMT2PlayerState>();
	if (!Character.HasAuthority() || !State || !Inventory.GetSlots().IsValidIndex(InventorySlot))
	{
		return EMT2ItemUseExecution::Rejected;
	}
	const int32 Amount = MT2ItemUtils::GetNumericSocket(Inventory.GetSlots()[InventorySlot], 0);
	// An empty one is worth nothing and is still spent; a full purse keeps the item.
	if (Amount > 0 && !State->AddYang(Amount))
	{
		return EMT2ItemUseExecution::Rejected;
	}
	return EMT2ItemUseExecution::Consume;
}
