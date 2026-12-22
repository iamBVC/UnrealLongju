/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "Skills/MT2SkillComponent.h"

#include "Characters/MT2CharacterBase.h"
#include "Components/MT2StatusEffectComponent.h"
#include "Components/MT2StatusEffectDefinition.h"
#include "Config/MT2GameplaySettings.h"
#include "Misc/DateTime.h"
#include "Net/UnrealNetwork.h"
#include "Persistence/MT2PersistenceComponent.h"
#include "Player/MT2PlayerState.h"
#include "Skills/MT2SkillDefinition.h"
#include "Skills/MT2SkillSet.h"
#include "Quests/MT2QuestManagerComponent.h"

UMT2SkillComponent::UMT2SkillComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
	SkillLevels.SetOwner(this);
}

void UMT2SkillComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(UMT2SkillComponent, SkillLevels, COND_OwnerOnly);
	DOREPLIFETIME(UMT2SkillComponent, SkillGroup);
}

EMT2CharacterRace UMT2SkillComponent::GetOwnerRace() const
{
	const AMT2PlayerState* State = Cast<AMT2PlayerState>(GetOwner());
	return State ? State->GetCharacterAppearance().Race : EMT2CharacterRace::Warrior;
}

int32 UMT2SkillComponent::GetOwnerCharacterLevel() const
{
	const AMT2PlayerState* State = Cast<AMT2PlayerState>(GetOwner());
	return State ? State->GetCharacterLevel() : 0;
}

bool UMT2SkillComponent::HasBookReadingEffect(FMT2AffectIdentifier AffectType) const
{
	const AMT2PlayerState* State = Cast<AMT2PlayerState>(GetOwner());
	const AMT2CharacterBase* Character = State ? Cast<AMT2CharacterBase>(State->GetPawn()) : nullptr;
	const UMT2StatusEffectComponent* Effects = Character ? Character->GetStatusEffectComponent() : nullptr;
	return Effects && Effects->HasEffectType(AffectType);
}

void UMT2SkillComponent::ConsumeBookReadingEffect(FMT2AffectIdentifier AffectType)
{
	AMT2PlayerState* State = Cast<AMT2PlayerState>(GetOwner());
	AMT2CharacterBase* Character = State ? Cast<AMT2CharacterBase>(State->GetPawn()) : nullptr;
	if (UMT2StatusEffectComponent* Effects = Character ? Character->GetStatusEffectComponent() : nullptr)
	{
		Effects->RemoveEffectsByType(AffectType);
	}
}

void UMT2SkillComponent::MarkPersistenceDirty() const
{
	if (AMT2PlayerState* State = Cast<AMT2PlayerState>(GetOwner()))
	{
		if (UMT2PersistenceComponent* Persistence = State->GetPersistenceComponent())
		{
			Persistence->MarkDirty();
		}
	}
}

int32 UMT2SkillComponent::GetSkillLevel(int32 SkillVnum) const
{
	return SkillLevels.GetSkillLevel(SkillVnum);
}

EMT2SkillMastery UMT2SkillComponent::GetSkillMastery(int32 SkillVnum) const
{
	return MT2SkillMastery::FromLevel(GetSkillLevel(SkillVnum));
}

TArray<FMT2SkillLevelEntry> UMT2SkillComponent::GetSkillLevels() const
{
	return SkillLevels.GetEntries();
}

UMT2SkillSet* UMT2SkillComponent::GetSkillSet() const
{
	if (SkillGroup == EMT2SkillGroup::None)
	{
		return nullptr;
	}
	const EMT2CharacterRace Race = GetOwnerRace();
	if (!CachedSkillSet || CachedSkillSetGroup != SkillGroup || CachedSkillSetRace != Race)
	{
		CachedSkillSet = UMT2SkillSet::FindSkillSet(Race, SkillGroup);
		CachedSkillSetGroup = SkillGroup;
		CachedSkillSetRace = Race;
	}
	return CachedSkillSet;
}

UMT2SkillDefinition* UMT2SkillComponent::FindSkillDefinition(int32 SkillVnum) const
{
	const UMT2SkillSet* SkillSet = GetSkillSet();
	return SkillSet ? SkillSet->FindSkill(SkillVnum) : nullptr;
}

bool UMT2SkillComponent::SelectSkillGroup(EMT2SkillGroup NewSkillGroup)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return false;
	}
	// Old SetSkillGroup: only groups 1/2, only once, only from character level 5.
	if ((NewSkillGroup != EMT2SkillGroup::First && NewSkillGroup != EMT2SkillGroup::Second) || SkillGroup != EMT2SkillGroup::None ||
		GetOwnerCharacterLevel() < UMT2GameplaySettings::Get().SkillGroupSelectLevel)
	{
		return false;
	}

	SkillGroup = NewSkillGroup;
	OnRep_SkillGroup();
	if (AMT2PlayerState* State = Cast<AMT2PlayerState>(GetOwner()))
	{
		State->ForceNetUpdate();
	}
	NotifySkillLevelsChanged();
	return true;
}

bool UMT2SkillComponent::CanLearnSkillByPoint(int32 SkillVnum) const
{
	const UMT2SkillDefinition* Skill = FindSkillDefinition(SkillVnum);
	if (!Skill || SkillGroup == EMT2SkillGroup::None)
	{
		return false;
	}
	// Job and horse skills take points, each from its own pool. Support skills level through books and
	// quests only (the old client hid their + button).
	const bool bHorseSkill = Skill->SkillType == EMT2SkillType::Horse;
	if (!bHorseSkill && Skill->SkillType != EMT2SkillType::Active)
	{
		return false;
	}
	if (SkillVnum == MT2SkillLimits::HorseWildAttackRangeSkillVnum && GetOwnerRace() != EMT2CharacterRace::Assassin)
	{
		return false;
	}

	const int32 CurrentLevel = GetSkillLevel(SkillVnum);
	// Point-ups only while Normal mastery (Master+ requires books/quests), below the proto cap,
	// past the character level limit, with the prerequisite satisfied - IsLearnableSkill +
	// SkillLevelUp(BY_POINT) gates combined.
	if (MT2SkillMastery::FromLevel(CurrentLevel) != EMT2SkillMastery::Normal ||
		CurrentLevel >= Skill->GetLearnableMaxLevel() ||
		Skill->HasSkillFlag(EMT2SkillFlag::DisableByPointUp) ||
		GetOwnerCharacterLevel() < Skill->LevelLimit)
	{
		return false;
	}
	if (Skill->PrerequisiteSkillVnum > 0 &&
		GetSkillLevel(Skill->PrerequisiteSkillVnum) < Skill->PrerequisiteSkillLevel &&
		GetSkillMastery(Skill->PrerequisiteSkillVnum) == EMT2SkillMastery::Normal)
	{
		return false;
	}

	const AMT2PlayerState* State = Cast<AMT2PlayerState>(GetOwner());
	return State && (bHorseSkill ? State->GetUnspentHorseSkillPoints() : State->GetUnspentSkillPoints()) > 0;
}

bool UMT2SkillComponent::IsHorseSkillPageAvailable() const
{
	return SkillGroup != EMT2SkillGroup::None &&
		GetSkillMastery(MT2SkillLimits::HorseRidingSkillVnum) != EMT2SkillMastery::Normal;
}

bool UMT2SkillComponent::LearnSkillByPoint(int32 SkillVnum)
{
	// Old SkillLevelUp also refuses any skill gain while transformed.
	if (!GetOwner() || !GetOwner()->HasAuthority() || !CanLearnSkillByPoint(SkillVnum) ||
		HasBookReadingEffect(FMT2AffectIdentifier::FromBuiltin(EMT2BuiltinAffect::Polymorph)))
	{
		return false;
	}

	AMT2PlayerState* State = Cast<AMT2PlayerState>(GetOwner());
	if (!State || !State->SpendSkillPoint(FindSkillDefinition(SkillVnum)->SkillType == EMT2SkillType::Horse
		? EMT2SkillPointPool::HorseSkill : EMT2SkillPointPool::Combat))
	{
		return false;
	}

	int32 NewLevel = GetSkillLevel(SkillVnum) + 1;

	// The authentic Master breakthrough: from level 17 each point-up rolls 1/(21-level) to jump
	// straight to 20 (guaranteed at 20). Book/quest progression past Master comes later.
	if (NewLevel >= 17 && FMath::RandRange(1, 21 - FMath::Min(20, NewLevel)) == 1)
	{
		NewLevel = 20;
	}

	SkillLevels.SetSkillLevel(SkillVnum, NewLevel);
	NotifySkillLevelsChanged();
	return true;
}

bool UMT2SkillComponent::CanReadSkillBook(int32 SkillVnum) const
{
	if (!FindSkillDefinition(SkillVnum))
	{
		return false;
	}
	// Books only carry a skill through the Master grades (M1..M10 -> G1); G1+ needs the grand-master path.
	if (GetSkillMastery(SkillVnum) != EMT2SkillMastery::Master)
	{
		return false;
	}
	const AMT2PlayerState* State = Cast<AMT2PlayerState>(GetOwner());
	const int64 Cost = FMath::Max<int64>(UMT2GameplaySettings::Get().SkillBookExperienceCost, 0);
	const bool bCooldownReady = GetSkillBookCooldownRemaining(SkillVnum) <= 0 ||
		HasBookReadingEffect(FMT2AffectIdentifier::FromBuiltin(EMT2BuiltinAffect::SkillBookNoCooldown));
	return State && State->GetExperience() >= Cost && bCooldownReady;
}

FText UMT2SkillComponent::GetSkillBookDenyReason(int32 SkillVnum) const
{
	if (SkillVnum <= 0)
	{
		return NSLOCTEXT("MT2SkillBook", "BadBook", "This book is not bound to a skill.");
	}

	// In the player's own class set: the only remaining gates are mastery grade and exp.
	if (FindSkillDefinition(SkillVnum))
	{
		const EMT2SkillMastery Mastery = GetSkillMastery(SkillVnum);
		if (Mastery == EMT2SkillMastery::Normal)
		{
			return NSLOCTEXT("MT2SkillBook", "NotMaster",
				"This skill must reach Master (M1) before a book can raise it.");
		}
		if (Mastery >= EMT2SkillMastery::GrandMaster)
		{
			return NSLOCTEXT("MT2SkillBook", "AlreadyGM",
				"This skill is already Grand Master; books no longer apply.");
		}
		const AMT2PlayerState* State = Cast<AMT2PlayerState>(GetOwner());
		const int64 Cost = FMath::Max<int64>(UMT2GameplaySettings::Get().SkillBookExperienceCost, 0);
		if (!State || State->GetExperience() < Cost)
		{
			return NSLOCTEXT("MT2SkillBook", "NoExp", "You need more experience to read a skill book.");
		}
		return GetSkillBookCooldownDenyReason(SkillVnum); // empty = eligible
	}

	// Not in the player's set: another class of the same race, or another race entirely?
	const EMT2CharacterRace MyRace = GetOwnerRace();
	for (EMT2SkillGroup Group : {EMT2SkillGroup::First,EMT2SkillGroup::Second})
	{
		const UMT2SkillSet* Set = UMT2SkillSet::FindSkillSet(MyRace, Group);
		if (Set && Set->ContainsSkill(SkillVnum))
		{
			return NSLOCTEXT("MT2SkillBook", "OtherClass", "This book is for another class.");
		}
	}
	for (int32 RaceIndex = 0; RaceIndex <= static_cast<int32>(EMT2CharacterRace::Shaman); ++RaceIndex)
	{
		const EMT2CharacterRace Race = static_cast<EMT2CharacterRace>(RaceIndex);
		if (Race == MyRace)
		{
			continue;
		}
		for (EMT2SkillGroup Group : {EMT2SkillGroup::First,EMT2SkillGroup::Second})
		{
			const UMT2SkillSet* Set = UMT2SkillSet::FindSkillSet(Race, Group);
			if (Set && Set->ContainsSkill(SkillVnum))
			{
				return NSLOCTEXT("MT2SkillBook", "OtherRace", "This book is for another race.");
			}
		}
	}
	return NSLOCTEXT("MT2SkillBook", "Unlearnable", "You cannot learn this skill.");
}

EMT2SkillBookResult UMT2SkillComponent::LearnSkillByBook(int32 SkillVnum, int32& OutReadsRemaining)
{
	OutReadsRemaining = 0;
	if (!GetOwner() || !GetOwner()->HasAuthority() || !CanReadSkillBook(SkillVnum))
	{
		return EMT2SkillBookResult::Denied;
	}
	AMT2PlayerState* State = Cast<AMT2PlayerState>(GetOwner());

	// Every read spends the configured flat EXP cost, whether it succeeds or not.
	const int64 Cost = FMath::Max<int64>(UMT2GameplaySettings::Get().SkillBookExperienceCost, 0);
	State->AddExperience(-Cost);

	const bool bGuaranteedSuccess = ConsumeBookReadingEffects();
	StartSkillBookCooldown(SkillVnum);
	return ResolveCountedBookRead(SkillVnum, bGuaranteedSuccess, OutReadsRemaining);
}

FText UMT2SkillComponent::GetSkillBookCooldownDenyReason(int32 SkillVnum) const
{
	const int64 Remaining = GetSkillBookCooldownRemaining(SkillVnum);
	if (Remaining <= 0 || HasBookReadingEffect(FMT2AffectIdentifier::FromBuiltin(EMT2BuiltinAffect::SkillBookNoCooldown)))
	{
		return FText::GetEmpty();
	}
	const int64 TotalMinutes = (Remaining + 59) / 60;
	return FText::Format(
		NSLOCTEXT("MT2SkillBook", "Cooldown",
			"You must wait {0}h {1}m before reading another book for this skill."),
		FText::AsNumber(TotalMinutes / 60), FText::AsNumber(TotalMinutes % 60));
}

bool UMT2SkillComponent::ConsumeBookReadingEffects()
{
	const FMT2AffectIdentifier Success = FMT2AffectIdentifier::FromBuiltin(EMT2BuiltinAffect::SkillBookGuaranteedSuccess);
	const bool bHadSuccessEffect = HasBookReadingEffect(Success);
	// Both one-shot items expire on the next accepted book read. The no-cooldown affect is consumed
	// even when this skill happened to be ready, matching the requested "next book" semantics.
	ConsumeBookReadingEffect(FMT2AffectIdentifier::FromBuiltin(EMT2BuiltinAffect::SkillBookNoCooldown));
	ConsumeBookReadingEffect(Success);
	return bHadSuccessEffect;
}

void UMT2SkillComponent::StartSkillBookCooldown(int32 SkillVnum)
{
	SkillBookCooldownEnds.Add(SkillVnum, FDateTime::UtcNow().ToUnixTimestamp() +
		FMath::Max(UMT2GameplaySettings::Get().SkillBookCooldownSeconds, 0));
}

EMT2SkillBookResult UMT2SkillComponent::ResolveCountedBookRead(
	int32 SkillVnum, bool bGuaranteedSuccess, int32& OutReadsRemaining)
{
	const int32 Level = GetSkillLevel(SkillVnum);
	// Successful reads already banked needed before level up. Below 20 every success is a level.
	const int32 Need = FMath::Max(Level - 20, 0);
	const int32 SuccessesForLevel = Need + 1;      // M1(20)=1, M2(21)=2, ... M10(29)=10
	int32& Count = MasteryReadCounts.FindOrAdd(SkillVnum);

	const float SuccessChance = FMath::Clamp(
		UMT2GameplaySettings::Get().SkillBookSuccessChance, 0.0f, 1.0f);
	if (!bGuaranteedSuccess && FMath::FRand() > SuccessChance)
	{
		OutReadsRemaining = SuccessesForLevel - Count;
		MarkPersistenceDirty();
		return EMT2SkillBookResult::Failed;
	}

	if (Count >= Need)
	{
		MasteryReadCounts.Remove(SkillVnum);
		SetSkillLevel(SkillVnum, Level + 1);       // M(n) -> M(n+1), or M10 -> G1
		MarkPersistenceDirty();
		return EMT2SkillBookResult::LeveledUp;
	}

	++Count;
	OutReadsRemaining = SuccessesForLevel - Count;
	MarkPersistenceDirty();
	return EMT2SkillBookResult::Progressed;
}

FText UMT2SkillComponent::GetTrainingBookDenyReason(const UMT2SkillDefinition& Skill) const
{
	if (Skill.SkillType != EMT2SkillType::Support || GetSkillLevel(Skill.Vnum) >= Skill.MaxLevel)
	{
		return NSLOCTEXT("MT2SkillBook", "TrainingMaximum", "This skill cannot be trained any further.");
	}
	// The original accepts the book without a group but never raises the skill, so the read is refused here.
	if (SkillGroup == EMT2SkillGroup::None)
	{
		return NSLOCTEXT("MT2SkillBook", "NoGroup", "You must choose a skill group before reading this book.");
	}
	if (GetOwnerCharacterLevel() < Skill.LevelLimit)
	{
		return NSLOCTEXT("MT2SkillBook", "TrainingLevel", "Your level is too low to train this skill.");
	}
	const AMT2PlayerState* State = Cast<AMT2PlayerState>(GetOwner());
	if (!State || State->GetExperience() < FMath::Max<int64>(UMT2GameplaySettings::Get().SkillBookExperienceCost, 0))
	{
		return NSLOCTEXT("MT2SkillBook", "NoExp", "You need more experience to read a skill book.");
	}
	return GetSkillBookCooldownDenyReason(Skill.Vnum);
}

EMT2SkillBookResult UMT2SkillComponent::LearnSkillByTrainingBook(
	const UMT2SkillDefinition& Skill, int32 SuccessPercent, int32& OutReadsRemaining)
{
	OutReadsRemaining = 0;
	if (!GetOwner() || !GetOwner()->HasAuthority() || !GetTrainingBookDenyReason(Skill).IsEmpty())
	{
		return EMT2SkillBookResult::Denied;
	}
	const bool bSuccessEffect = ConsumeBookReadingEffects();
	StartSkillBookCooldown(Skill.Vnum);
	if (SuccessPercent <= 0)
	{
		Cast<AMT2PlayerState>(GetOwner())->AddExperience(
			-FMath::Max<int64>(UMT2GameplaySettings::Get().SkillBookExperienceCost, 0));
		return ResolveCountedBookRead(Skill.Vnum, bSuccessEffect, OutReadsRemaining);
	}
	// Books with their own chance only require the experience; the original does not deduct it.
	const int32 Percent = FMath::Min(SuccessPercent, 100);
	const bool bSucceeded = FMath::RandRange(1, 100) <= Percent + (bSuccessEffect ? Percent / 2 : 0);
	if (bSucceeded)
	{
		SetSkillLevel(Skill.Vnum, GetSkillLevel(Skill.Vnum) + 1);
	}
	MarkPersistenceDirty();
	return bSucceeded ? EMT2SkillBookResult::LeveledUp : EMT2SkillBookResult::Failed;
}

FText UMT2SkillComponent::GetHorseTrainingDenyReason() const
{
	const AMT2PlayerState* State = Cast<AMT2PlayerState>(GetOwner());
	const int32 SharedLevels = GetSkillLevel(MT2SkillLimits::HorseChargeSkillVnum) + GetSkillLevel(MT2SkillLimits::HorseEscapeSkillVnum);
	const int32 AttackLevel = FMath::Max(
		GetSkillLevel(MT2SkillLimits::HorseWildAttackSkillVnum), GetSkillLevel(MT2SkillLimits::HorseWildAttackRangeSkillVnum));
	if (!State || State->GetUnspentHorseSkillPoints() >= MT2SkillLimits::MaxUnspentHorseTrainingPoints ||
		AttackLevel + SharedLevels >= MT2SkillLimits::MaxTrainedHorseSkillLevels)
	{
		return NSLOCTEXT("MT2SkillBook", "HorseMaximum", "You cannot learn anything more from riding manuals.");
	}
	return GetSkillBookCooldownDenyReason(MT2SkillLimits::HorseRidingSkillVnum);
}

bool UMT2SkillComponent::TrainHorseSkillPoint(int32 SuccessPercent)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || !GetHorseTrainingDenyReason().IsEmpty())
	{
		return false;
	}
	// The success affect does not apply to this manual, so it is kept for a book that uses it.
	ConsumeBookReadingEffect(FMT2AffectIdentifier::FromBuiltin(EMT2BuiltinAffect::SkillBookNoCooldown));
	if (FMath::RandRange(1, 100) > SuccessPercent ||
		!Cast<AMT2PlayerState>(GetOwner())->AwardSkillPoint(EMT2SkillPointPool::HorseSkill))
	{
		return false;
	}
	StartSkillBookCooldown(MT2SkillLimits::HorseRidingSkillVnum);
	MarkPersistenceDirty();
	return true;
}

TArray<int32> UMT2SkillComponent::GetUnlearnedSkillsWithBookState() const
{
	TArray<int32> Result;
	for (const TPair<int32, int64>& Entry : SkillBookCooldownEnds)
	{
		if (GetSkillLevel(Entry.Key) <= 0 && GetSkillBookCooldownRemaining(Entry.Key) > 0) Result.Add(Entry.Key);
	}
	for (const TPair<int32, int32>& Entry : MasteryReadCounts)
	{
		if (GetSkillLevel(Entry.Key) <= 0 && Entry.Value > 0) Result.AddUnique(Entry.Key);
	}
	return Result;
}

int32 UMT2SkillComponent::GetMasteryReadCount(int32 SkillVnum) const
{
	const int32* Count = MasteryReadCounts.Find(SkillVnum);
	return Count ? *Count : 0;
}

int32 UMT2SkillComponent::GetGrandMasterReadCount(int32 SkillVnum) const
{
	const AMT2PlayerState* State = Cast<AMT2PlayerState>(GetOwner());
	const UMT2QuestManagerComponent* Manager = State ? State->GetQuestManagerComponent() : nullptr;
	const FName Flag(*FString::Printf(TEXT("training_grandmaster_skill.skill%d"), SkillVnum));
	if (Manager) { return Manager->GetQuestFlag(Flag); }
	return GrandMasterReadCounts.FindRef(SkillVnum);
}

bool UMT2SkillComponent::CanTrainGrandMasterSkill(int32 SkillVnum) const
{
	if (SkillVnum <= 0 || SkillVnum >= 255 || GetSkillMastery(SkillVnum) != EMT2SkillMastery::GrandMaster) { return false; }
	const UMT2SkillDefinition* Skill = FindSkillDefinition(SkillVnum);
	if (!Skill) { Skill = UMT2SkillSet::FindSkillAcrossSets(SkillVnum); }
	if (!Skill || Skill->LegacySkillType.Type==EMT2LegacySkillClass::Unspecified ||
		Skill->LegacySkillType.Type==EMT2LegacySkillClass::Support || Skill->LegacySkillType.Type==EMT2LegacySkillClass::Unsupported) { return false; }
	// IsLearnableSkill: the chosen group need not contain this skill; raw proto job owns eligibility.
	if (Skill->LegacySkillType.Type == EMT2LegacySkillClass::Horse)
	{
		return SkillVnum != 140 || GetOwnerRace() == EMT2CharacterRace::Assassin;
	}
	if (SkillGroup == EMT2SkillGroup::None) { return false; }
	EMT2LegacySkillClass RaceClass=EMT2LegacySkillClass::Unspecified;
	switch (GetOwnerRace())
	{
	case EMT2CharacterRace::Warrior: RaceClass=EMT2LegacySkillClass::Warrior; break;
	case EMT2CharacterRace::Assassin: RaceClass=EMT2LegacySkillClass::Assassin; break;
	case EMT2CharacterRace::Sura: RaceClass=EMT2LegacySkillClass::Sura; break;
	case EMT2CharacterRace::Shaman: RaceClass=EMT2LegacySkillClass::Shaman; break;
	}
	if (Skill->LegacySkillType.Type == RaceClass) { return true; }
	if (Skill->LegacySkillType.Type == EMT2LegacySkillClass::AntiSkill && SkillVnum >= 112 && SkillVnum <= 119)
	{
		const int32 First = SkillVnum < 116 ? 112 : 116;
		for (int32 Vnum = First; Vnum < First + 4; ++Vnum)
		{
			if (Vnum != SkillVnum && GetSkillLevel(Vnum) != 0) { return false; }
		}
		return true;
	}
	return false;
}

bool UMT2SkillComponent::TrainGrandMasterSkill(int32 SkillVnum)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() ||
		!CanTrainGrandMasterSkill(SkillVnum))
	{
		return false;
	}

	const int32 Level = GetSkillLevel(SkillVnum);
	const int32 GradeIndex = FMath::Clamp(Level - 30, 0, 9);
	const UMT2GameplaySettings& Settings = UMT2GameplaySettings::Get();
	if (!Settings.GrandMasterSuccessDenominators.IsValidIndex(GradeIndex) ||
		!Settings.GrandMasterMinimumReads.IsValidIndex(GradeIndex) || !Settings.GrandMasterMaximumReads.IsValidIndex(GradeIndex) ||
		Settings.GrandMasterSuccessDenominators[GradeIndex] <= 0 || Settings.GrandMasterMinimumReads[GradeIndex] < 0 ||
		Settings.GrandMasterMaximumReads[GradeIndex] < Settings.GrandMasterMinimumReads[GradeIndex])
	{
		UE_LOG(LogTemp, Error, TEXT("Invalid grand-master configuration for grade %d"), GradeIndex + 1);
		return false;
	}
	int32 Denominator = Settings.GrandMasterSuccessDenominators[GradeIndex];
	const int32 MinimumReads = Settings.GrandMasterMinimumReads[GradeIndex];
	const int32 MaximumReads = Settings.GrandMasterMaximumReads[GradeIndex];

	const int32 PreviousReads = GetGrandMasterReadCount(SkillVnum);
	if (PreviousReads == MAX_int32) { return false; }
	const int32 TotalReads = PreviousReads + 1;
	GrandMasterReadCounts.Add(SkillVnum, TotalReads);
	if (AMT2PlayerState* State = Cast<AMT2PlayerState>(GetOwner()))
	{
		State->GetQuestManagerComponent()->SetQuestFlag(
			FName(*FString::Printf(TEXT("training_grandmaster_skill.skill%d"), SkillVnum)), TotalReads);
	}
	if (HasBookReadingEffect(FMT2AffectIdentifier::FromBuiltin(EMT2BuiltinAffect::SkillBookGuaranteedSuccess)))
	{
		Denominator = Denominator / 2 + Denominator % 2;
		ConsumeBookReadingEffect(FMT2AffectIdentifier::FromBuiltin(EMT2BuiltinAffect::SkillBookGuaranteedSuccess));
	}
	bool bSucceeded = FMath::RandRange(1, Denominator) == 2;
	if (TotalReads < MinimumReads)
	{
		bSucceeded = false;
	}
	else if (TotalReads > MaximumReads)
	{
		bSucceeded = true;
	}

	if (bSucceeded)
	{
		SetSkillLevel(SkillVnum, FMath::Min(Level + 1, MT2SkillLimits::MaxSkillLevel));
	}
	// Legacy LearnGrandMasterSkill does not enforce this deadline (its check is commented out).
	// The calling quest owns its separate next_time gate. Accepted failures still set the skill deadline.
	RestoreSkillBookCooldown(SkillVnum, FDateTime::UtcNow().ToUnixTimestamp() + FMath::RandRange(28800, 43200));
	MarkPersistenceDirty();
	return bSucceeded;
}

void UMT2SkillComponent::RestoreGrandMasterReadCount(int32 SkillVnum, int32 Count)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}
	if (Count > 0)
	{
		GrandMasterReadCounts.Add(SkillVnum, Count);
	}
	else
	{
		GrandMasterReadCounts.Remove(SkillVnum);
	}
	if (AMT2PlayerState* State = Cast<AMT2PlayerState>(GetOwner()))
	{
		State->GetQuestManagerComponent()->SetQuestFlag(
			FName(*FString::Printf(TEXT("training_grandmaster_skill.skill%d"), SkillVnum)), FMath::Max(Count, 0));
	}
}

void UMT2SkillComponent::MigrateLegacyGrandMasterReadCounts()
{
	AMT2PlayerState* State = Cast<AMT2PlayerState>(GetOwner());
	UMT2QuestManagerComponent* Manager = State ? State->GetQuestManagerComponent() : nullptr;
	if (!Manager || !State->HasAuthority()) { return; }
	for (const auto& Entry : GrandMasterReadCounts)
	{
		const FName Flag(*FString::Printf(TEXT("training_grandmaster_skill.skill%d"), Entry.Key));
		if (!Manager->HasQuestFlag(Flag)) { Manager->SetQuestFlag(Flag, Entry.Value); }
	}
}

int64 UMT2SkillComponent::GetSkillBookCooldownEnd(int32 SkillVnum) const
{
	return SkillBookCooldownEnds.FindRef(SkillVnum);
}

int64 UMT2SkillComponent::GetSkillBookCooldownRemaining(int32 SkillVnum) const
{
	return FMath::Max<int64>(
		GetSkillBookCooldownEnd(SkillVnum) - FDateTime::UtcNow().ToUnixTimestamp(), 0);
}

void UMT2SkillComponent::RestoreMasteryReadCount(int32 SkillVnum, int32 Count)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}
	if (Count > 0)
	{
		MasteryReadCounts.Add(SkillVnum, Count);
	}
	else
	{
		MasteryReadCounts.Remove(SkillVnum);
	}
}

void UMT2SkillComponent::RestoreSkillBookCooldown(int32 SkillVnum, int64 CooldownEndUnix)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}
	if (CooldownEndUnix > FDateTime::UtcNow().ToUnixTimestamp())
	{
		SkillBookCooldownEnds.Add(SkillVnum, CooldownEndUnix);
	}
	else
	{
		SkillBookCooldownEnds.Remove(SkillVnum);
	}
}

bool UMT2SkillComponent::SetSkillLevel(int32 SkillVnum, int32 NewLevel)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || !SkillLevels.SetSkillLevel(SkillVnum, NewLevel))
	{
		return false;
	}

	NotifySkillLevelsChanged();
	GetOwner()->ForceNetUpdate();
	return true;
}

bool UMT2SkillComponent::ForgetSkillByItem(int32 SkillVnum)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || SkillVnum <= 0 || SkillVnum >= MT2SkillLimits::MaxSkillVnumExclusive ||
		SkillGroup == EMT2SkillGroup::None || GetSkillLevel(SkillVnum) <= 0 ||
		GetSkillMastery(SkillVnum) != EMT2SkillMastery::Normal ||
		HasBookReadingEffect(FMT2AffectIdentifier::FromBuiltin(EMT2BuiltinAffect::Polymorph)))
	{
		return false;
	}

	const UMT2SkillDefinition* Skill = UMT2SkillSet::FindSkillAcrossSets(SkillVnum);
	if (!Skill || GetSkillLevel(SkillVnum) >= MT2SkillLimits::MaxSkillLevel) return false;

	const EMT2LegacySkillClass SkillClass = Skill->LegacySkillType.Type;
	EMT2SkillPointPool PointPool;
	switch (SkillClass)
	{
	case EMT2LegacySkillClass::Support:
		if (GetSkillLevel(SkillVnum) >= Skill->MaxLevel) return false;
		PointPool = EMT2SkillPointPool::SubSkill;
		break;
	case EMT2LegacySkillClass::Horse:
		if (SkillVnum == 140 && GetOwnerRace() != EMT2CharacterRace::Assassin) return false;
		PointPool = EMT2SkillPointPool::HorseSkill;
		break;
	case EMT2LegacySkillClass::Warrior:
		if (GetOwnerRace() != EMT2CharacterRace::Warrior) return false;
		PointPool = EMT2SkillPointPool::Combat;
		break;
	case EMT2LegacySkillClass::Assassin:
		if (GetOwnerRace() != EMT2CharacterRace::Assassin) return false;
		PointPool = EMT2SkillPointPool::Combat;
		break;
	case EMT2LegacySkillClass::Sura:
		if (GetOwnerRace() != EMT2CharacterRace::Sura) return false;
		PointPool = EMT2SkillPointPool::Combat;
		break;
	case EMT2LegacySkillClass::Shaman:
		if (GetOwnerRace() != EMT2CharacterRace::Shaman) return false;
		PointPool = EMT2SkillPointPool::Combat;
		break;
	case EMT2LegacySkillClass::AntiSkill:
		{
			const UMT2GameplaySettings& Settings = UMT2GameplaySettings::Get();
			const int32 First = Settings.AntiSkillForgetMinimumSkillVnum;
			const int32 Last = Settings.AntiSkillForgetMaximumSkillVnum;
			const int32 FamilySize = (Last - First + 1) / 2;
			if (FamilySize <= 0 || SkillVnum < First || SkillVnum > Last) return false;
			const int32 FamilyFirst = SkillVnum < First + FamilySize ? First : First + FamilySize;
			const int32 FamilyLast = SkillVnum < First + FamilySize ? First + FamilySize - 1 : Last;
			for (int32 OtherSkill = FamilyFirst; OtherSkill <= FamilyLast; ++OtherSkill)
				if (OtherSkill != SkillVnum && GetSkillLevel(OtherSkill) > 0) return false;
		}
		PointPool = EMT2SkillPointPool::Combat;
		break;
	default:
		return false;
	}

	AMT2PlayerState* State = Cast<AMT2PlayerState>(GetOwner());
	if (!State) return false;
	int32 CurrentPoolPoints = 0;
	switch (PointPool)
	{
	case EMT2SkillPointPool::Combat: CurrentPoolPoints = State->GetUnspentSkillPoints(); break;
	case EMT2SkillPointPool::SubSkill: CurrentPoolPoints = State->GetUnspentSubSkillPoints(); break;
	case EMT2SkillPointPool::HorseSkill: CurrentPoolPoints = State->GetUnspentHorseSkillPoints(); break;
	}
	if (CurrentPoolPoints == MAX_int32) return false;
	const int32 OldLevel = GetSkillLevel(SkillVnum);
	if (!SetSkillLevel(SkillVnum, OldLevel - 1)) return false;
	if (!State->AwardSkillPoint(PointPool))
	{
		// Roll the level back if point storage unexpectedly refuses the validated refund.
		SetSkillLevel(SkillVnum, OldLevel);
		return false;
	}
	MarkPersistenceDirty();
	return true;
}

void UMT2SkillComponent::ResetAllSkills()
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}
	const TArray<FMT2SkillLevelEntry> ExistingSkills = SkillLevels.GetEntries();
	for (const FMT2SkillLevelEntry& Skill : ExistingSkills)
	{
		SkillLevels.SetSkillLevel(Skill.SkillVnum, 0);
	}
	SkillGroup = EMT2SkillGroup::None;
	MasteryReadCounts.Reset();
	GrandMasterReadCounts.Reset();
	SkillBookCooldownEnds.Reset();
	OnRep_SkillGroup();
	NotifySkillLevelsChanged();
	GetOwner()->ForceNetUpdate();
}

void UMT2SkillComponent::ServerLearnSkillByPoint_Implementation(int32 SkillVnum)
{
	LearnSkillByPoint(SkillVnum);
}

void UMT2SkillComponent::ServerSelectSkillGroup_Implementation(EMT2SkillGroup NewSkillGroup)
{
	SelectSkillGroup(NewSkillGroup);
}

void UMT2SkillComponent::OnRep_SkillGroup()
{
	CachedSkillSet = nullptr;
	OnSkillGroupChanged.Broadcast(SkillGroup);
}

void UMT2SkillComponent::RestorePersistedSkillGroup(int32 SavedSkillGroup)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}
	const EMT2SkillGroup ClampedGroup = static_cast<EMT2SkillGroup>(FMath::Clamp(SavedSkillGroup, 0, 2));
	if (SkillGroup != ClampedGroup)
	{
		SkillGroup = ClampedGroup;
		OnRep_SkillGroup();
	}
}

void UMT2SkillComponent::NotifyCooldownStarted(int32 SkillVnum, float CooldownSeconds)
{
	if (SkillVnum <= 0 || CooldownSeconds <= 0.0f || !GetWorld())
	{
		return;
	}
	FClientCooldown& Cooldown = ClientCooldowns.FindOrAdd(SkillVnum);
	Cooldown.EndTime = GetWorld()->GetTimeSeconds() + CooldownSeconds;
	Cooldown.Duration = CooldownSeconds;
}

float UMT2SkillComponent::GetCooldownRemaining(int32 SkillVnum, float& OutDuration) const
{
	OutDuration = 0.0f;
	const FClientCooldown* Cooldown = ClientCooldowns.Find(SkillVnum);
	if (!Cooldown || !GetWorld())
	{
		return 0.0f;
	}
	const double Remaining = Cooldown->EndTime - GetWorld()->GetTimeSeconds();
	if (Remaining <= 0.0)
	{
		return 0.0f;
	}
	OutDuration = Cooldown->Duration;
	return static_cast<float>(Remaining);
}

void UMT2SkillComponent::NotifySkillLevelsChanged()
{
	OnSkillLevelsChanged.Broadcast();
}
