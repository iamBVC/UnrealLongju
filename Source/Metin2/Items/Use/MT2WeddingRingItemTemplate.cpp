/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/


#include "Items/Use/MT2WeddingRingItemTemplate.h"

#include "Characters/MT2PlayerCharacter.h"
#include "Marriage/MT2MarriageSubsystem.h"
#include "Storage/MT2StorageComponent.h"

EMT2ItemUseExecution UMT2WeddingRingItemTemplate::ExecuteUse(
	AMT2PlayerCharacter& Character, UMT2InventoryComponent& Inventory, int32 InventorySlot) const
{
	UMT2MarriageSubsystem* Marriages = UMT2MarriageSubsystem::Get(&Character);
	return Marriages && Character.HasAuthority() && !Character.IsStunned() &&
		!Character.GetStorageComponent()->RefuseTravel() && Marriages->TeleportToSpouse(Character)
		? EMT2ItemUseExecution::Accepted : EMT2ItemUseExecution::Rejected;
}
