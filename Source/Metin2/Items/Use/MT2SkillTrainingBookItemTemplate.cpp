/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "Items/Use/MT2SkillTrainingBookItemTemplate.h"
#include "Characters/MT2PlayerCharacter.h"
#include "Components/MT2StatusEffectComponent.h"
#include "Player/MT2PlayerController.h"
#include "Player/MT2PlayerState.h"
#include "Skills/MT2SkillComponent.h"
#include "Skills/MT2SkillDefinition.h"

#define LOCTEXT_NAMESPACE "MT2TrainingBook"

EMT2ItemUseExecution UMT2SkillTrainingBookItemTemplate::ExecuteUse(
	AMT2PlayerCharacter& Character, UMT2InventoryComponent& Inventory, int32 InventorySlot) const
{
	const AMT2PlayerState* State = Character.GetPlayerState<AMT2PlayerState>();
	UMT2SkillComponent* Skills = State ? State->GetSkillComponent() : nullptr;
	if (!Character.HasAuthority() || !Skills)
	{
		return EMT2ItemUseExecution::Rejected;
	}
	auto Say = [Controller = Cast<AMT2PlayerController>(Character.GetController())](const FText& Message)
	{
		if (Controller) Controller->SendSystemChatMessage(Message.ToString());
	};
	auto Reject = [&Say](const FText& Reason)
	{
		Say(Reason);
		return EMT2ItemUseExecution::Rejected;
	};

	if (!TrainedSkill)
	{
		return Reject(LOCTEXT("NoSkill", "There is nothing to learn from this book."));
	}
	const UMT2StatusEffectComponent* Effects = Character.GetStatusEffectComponent();
	if (Effects && Effects->HasEffectType(FMT2AffectIdentifier::FromBuiltin(EMT2BuiltinAffect::Polymorph)))
	{
		return Reject(LOCTEXT("Polymorphed", "You cannot read books while transformed."));
	}
	const int32 Level = Skills->GetSkillLevel(TrainedSkill->Vnum);
	if (NativeEmpire != EMT2Empire::None && State->GetEmpire() == NativeEmpire)
	{
		return Reject(LOCTEXT("NativeLanguage", "You already understand this language perfectly."));
	}
	if (Level >= SkillLevelLimit)
	{
		return Reject(LOCTEXT("TooEasy", "This book cannot teach you anything more."));
	}
	if (Level < MinimumSkillLevel)
	{
		return Reject(LOCTEXT("TooHard", "This book is too difficult to understand."));
	}
	const int32 RequiredLevel = RequiredCharacterLevels.IsEmpty()
		? 0 : RequiredCharacterLevels[FMath::Min(Level, RequiredCharacterLevels.Num() - 1)];
	if (State->GetCharacterLevel() < RequiredLevel)
	{
		return Reject(FText::Format(LOCTEXT("CharacterLevel", "You must reach level {0} to read this book."), RequiredLevel));
	}
	if (const FText Reason = Skills->GetTrainingBookDenyReason(*TrainedSkill); !Reason.IsEmpty())
	{
		return Reject(Reason);
	}

	int32 ReadsRemaining = 0;
	const EMT2SkillBookResult Result = Skills->LearnSkillByTrainingBook(*TrainedSkill, SuccessChancePercent, ReadsRemaining);
	const FText Name = TrainedSkill->GetGradeDisplayName(EMT2SkillMastery::Normal);
	switch (Result)
	{
	case EMT2SkillBookResult::LeveledUp:
		Say(FText::Format(LOCTEXT("LevelUp", "[Skill] {0}: read succeeded! Now level {1}."),
			Name, Skills->GetSkillLevel(TrainedSkill->Vnum)));
		return EMT2ItemUseExecution::Consume;
	case EMT2SkillBookResult::Progressed:
		Say(FText::Format(LOCTEXT("Progress", "[Skill] {0}: read succeeded, {1} more to level up."), Name, ReadsRemaining));
		return EMT2ItemUseExecution::Consume;
	case EMT2SkillBookResult::Failed:
		Say(FText::Format(LOCTEXT("Failed", "[Skill] {0}: read failed."), Name));
		return EMT2ItemUseExecution::Consume;
	default:
		return EMT2ItemUseExecution::Rejected;
	}
}

#undef LOCTEXT_NAMESPACE
