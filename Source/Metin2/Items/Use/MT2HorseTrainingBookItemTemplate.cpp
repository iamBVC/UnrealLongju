/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "Items/Use/MT2HorseTrainingBookItemTemplate.h"
#include "Characters/MT2PlayerCharacter.h"
#include "Components/MT2StatusEffectComponent.h"
#include "Player/MT2PlayerController.h"
#include "Player/MT2PlayerState.h"
#include "Skills/MT2SkillComponent.h"

#define LOCTEXT_NAMESPACE "MT2TrainingBook"

EMT2ItemUseExecution UMT2HorseTrainingBookItemTemplate::ExecuteUse(
	AMT2PlayerCharacter& Character, UMT2InventoryComponent& Inventory, int32 InventorySlot) const
{
	const AMT2PlayerState* State = Character.GetPlayerState<AMT2PlayerState>();
	UMT2SkillComponent* Skills = State ? State->GetSkillComponent() : nullptr;
	if (!Character.HasAuthority() || !Skills)
	{
		return EMT2ItemUseExecution::Rejected;
	}
	const UMT2StatusEffectComponent* Effects = Character.GetStatusEffectComponent();
	const FText Reason = Effects && Effects->HasEffectType(FMT2AffectIdentifier::FromBuiltin(EMT2BuiltinAffect::Polymorph))
		? LOCTEXT("Polymorphed", "You cannot read books while transformed.")
		: State->GetCharacterLevel() < RequiredCharacterLevel
		? FText::Format(LOCTEXT("CharacterLevel", "You must reach level {0} to read this book."), RequiredCharacterLevel)
		: Skills->GetHorseTrainingDenyReason();
	AMT2PlayerController* Controller = Cast<AMT2PlayerController>(Character.GetController());
	if (!Reason.IsEmpty())
	{
		if (Controller) Controller->SendSystemChatMessage(Reason.ToString());
		return EMT2ItemUseExecution::Rejected;
	}
	const bool bLearned = Skills->TrainHorseSkillPoint(SuccessChancePercent);
	if (Controller)
	{
		Controller->SendSystemChatMessage((bLearned
			? LOCTEXT("HorsePoint", "You gained a horse skill point from the riding manual.")
			: LOCTEXT("HorseFailed", "You failed to understand the riding manual.")).ToString());
	}
	return EMT2ItemUseExecution::Consume;
}

#undef LOCTEXT_NAMESPACE
