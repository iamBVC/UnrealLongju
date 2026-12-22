/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "Items/Use/MT2HairDyeItemTemplate.h"
#include "Characters/MT2PlayerCharacter.h"
#include "Items/MT2InventoryComponent.h"
#include "Player/MT2PlayerController.h"
#include "Player/MT2PlayerState.h"
#include "Quests/MT2QuestManagerComponent.h"

#define LOCTEXT_NAMESPACE "MT2HairDye"

EMT2ItemUseExecution UMT2HairDyeItemTemplate::ExecuteUse(
	AMT2PlayerCharacter& Character, UMT2InventoryComponent& Inventory, int32 InventorySlot) const
{
	// Shapes from 1001 up are hairstyles, which the original cannot recolour.
	constexpr int32 FirstHairstyleShape = 1001;
	constexpr int32 HairWearSlot = 20;
	AMT2PlayerState* State = Character.GetPlayerState<AMT2PlayerState>();
	UMT2QuestManagerComponent* Quests = State ? State->GetQuestManagerComponent() : nullptr;
	if (!Character.HasAuthority() || !Quests || LastDyeLevelFlag.IsNone())
	{
		return EMT2ItemUseExecution::Rejected;
	}
	auto Reject = [Controller = Cast<AMT2PlayerController>(Character.GetController())](const FText& Reason)
	{
		if (Controller) Controller->SendSystemChatMessage(Reason.ToString());
		return EMT2ItemUseExecution::Rejected;
	};
	const TArray<FMT2ItemSlot>& Worn = Inventory.GetEquipment();
	if (State->GetHairShape() >= FirstHairstyleShape || (Worn.IsValidIndex(HairWearSlot) && !Worn[HairWearSlot].IsEmpty()))
	{
		return Reject(LOCTEXT("Hairstyle", "You cannot dye or bleach your current hairstyle."));
	}
	const int32 LastDyeLevel = Quests->GetQuestFlag(LastDyeLevelFlag);
	if (HairShape != 0 && LastDyeLevel > 0 && State->GetCharacterLevel() < LastDyeLevel + LevelsBetweenDyes)
	{
		return Reject(FText::Format(LOCTEXT("Wait", "You can dye your hair again at level {0}."),
			FText::AsNumber(LastDyeLevel + LevelsBetweenDyes)));
	}
	if (!State->SetHairShape(HairShape))
	{
		return EMT2ItemUseExecution::Rejected;
	}
	Quests->SetQuestFlag(LastDyeLevelFlag, HairShape == 0 ? 0 : State->GetCharacterLevel());
	return EMT2ItemUseExecution::Consume;
}

#undef LOCTEXT_NAMESPACE
