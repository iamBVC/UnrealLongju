/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "Items/Use/MT2StatResetItemTemplate.h"
#include "Characters/MT2PlayerCharacter.h"
#include "Player/MT2PlayerState.h"

EMT2ItemUseExecution UMT2StatResetItemTemplate::ExecuteUse(
	AMT2PlayerCharacter& Character, UMT2InventoryComponent& Inventory, int32 InventorySlot) const
{
	AMT2PlayerState* State = Character.GetPlayerState<AMT2PlayerState>();
	return Character.HasAuthority() && State && State->AddStatResetCount(1)
		? EMT2ItemUseExecution::Consume : EMT2ItemUseExecution::Rejected;
}
