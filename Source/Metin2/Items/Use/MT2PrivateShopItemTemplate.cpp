/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "Items/Use/MT2PrivateShopItemTemplate.h"

#include "Characters/MT2PlayerCharacter.h"
#include "Trade/MT2PrivateShopComponent.h"

EMT2ItemUseExecution UMT2PrivateShopItemTemplate::ExecuteUse(
	AMT2PlayerCharacter& Character, UMT2InventoryComponent& Inventory, int32 InventorySlot) const
{
	return Character.HasAuthority() && Character.GetPrivateShop()->OpenBuilder(bRemembersPrices)
		? EMT2ItemUseExecution::Accepted : EMT2ItemUseExecution::Rejected;
}
