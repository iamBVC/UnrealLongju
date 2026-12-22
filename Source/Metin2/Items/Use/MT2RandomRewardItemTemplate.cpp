/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "Items/Use/MT2RandomRewardItemTemplate.h"
#include "Characters/MT2PlayerCharacter.h"
#include "Items/MT2InventoryComponent.h"

int32 UMT2RandomRewardItemTemplate::GetTotalWeight() const
{
	int64 Total = 0;
	for (const auto& Reward : Rewards) Total += FMath::Max(Reward.Weight, 0);
	return static_cast<int32>(FMath::Min<int64>(Total, MAX_int32));
}

const FMT2RandomItemReward* UMT2RandomRewardItemTemplate::SelectReward(int32 Roll) const
{
	if (Roll < 0) return nullptr;
	int64 Remaining = Roll;
	for (const auto& Reward : Rewards)
	{
		if (Reward.Weight <= 0) continue;
		if (Remaining < Reward.Weight) return &Reward;
		Remaining -= Reward.Weight;
	}
	return nullptr;
}

EMT2ItemUseExecution UMT2RandomRewardItemTemplate::ExecuteUse(
	AMT2PlayerCharacter& Character, UMT2InventoryComponent& Inventory, int32 InventorySlot) const
{
	const int32 Total = GetTotalWeight();
	if (!Character.HasAuthority() || Inventory.GetOwner() != &Character || Total <= 0) return EMT2ItemUseExecution::Rejected;
	const FMT2RandomItemReward* Reward = SelectReward(FMath::RandHelper(Total));
	if (!Reward) return EMT2ItemUseExecution::Rejected;
	const auto* Item = Reward->ItemTemplate.GetDefaultObject();
	// The exchange is atomic: a full bag keeps the source item instead of dropping the reward.
	return Inventory.ExchangeItemAtSlot(InventorySlot, 1, Item ? Item->Vnum : 0, Item ? 1 : 0)
		? EMT2ItemUseExecution::Accepted : EMT2ItemUseExecution::Rejected;
}
