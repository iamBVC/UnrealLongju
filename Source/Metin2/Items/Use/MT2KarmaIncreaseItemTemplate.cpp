/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "Items/Use/MT2KarmaIncreaseItemTemplate.h"
#include "Characters/MT2PlayerCharacter.h"
#include "Player/MT2PlayerState.h"
#include "Quests/MT2QuestManagerComponent.h"

EMT2ItemUseExecution UMT2KarmaIncreaseItemTemplate::ExecuteUse(
	AMT2PlayerCharacter& Character, UMT2InventoryComponent& Inventory, int32 InventorySlot) const
{
	AMT2PlayerState* State = Character.GetPlayerState<AMT2PlayerState>();
	UMT2QuestManagerComponent* Quests = State ? State->GetQuestManagerComponent() : nullptr;
	if (!Character.HasAuthority() || !Quests || KarmaGranted <= 0 || LastUseFlag.IsNone() ||
		State->GetRawAlignment() >= MT2KarmaLimits::LegacyRawMaximum)
		return EMT2ItemUseExecution::Rejected;
	const int64 Now = FDateTime::UtcNow().ToUnixTimestamp();
	if (Now - Quests->GetQuestFlag(LastUseFlag) < int64(FMath::Max(CooldownHours, 0)) * 3600)
		return EMT2ItemUseExecution::Rejected;
	State->SetRawAlignment(static_cast<int32>(FMath::Min<int64>(
		int64(State->GetRawAlignment()) + int64(KarmaGranted) * 10, MT2KarmaLimits::LegacyRawMaximum)));
	Quests->SetQuestFlag(LastUseFlag, static_cast<int32>(Now));
	return EMT2ItemUseExecution::Consume;
}
