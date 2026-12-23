/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/


#include "Player/MT2ForeignSpeech.h"

#include "Characters/MT2PlayerCharacter.h"
#include "Config/MT2GameplaySettings.h"
#include "Items/MT2InventoryComponent.h"
#include "Items/Templates/MT2ItemUniqueTemplate.h"
#include "Player/MT2PlayerState.h"
#include "Skills/MT2SkillComponent.h"
#include "Skills/MT2SkillDefinition.h"
#include "Skills/MT2SkillSet.h"

namespace
{
	// One alphabet per kingdom, as in the original lang1-3.cvt. Those files are not among the
	// original sources, so these letters are our own.
	const TCHAR* const Alphabets[] = {
		TEXT("epmjulxnorckwyashfvdiqtgzb"),
		TEXT("iwblutkxovchgreqypnzajsdfm"),
		TEXT("elnxoskfapjbzguhrwtvicdymq"),
	};

	// The languages are not in the skill sets of the classes, and searching all skills for every line
	// of chat would be slow.
	const UMT2SkillDefinition* FindLanguageSkill(int32 SkillVnum)
	{
		static TMap<int32, TWeakObjectPtr<const UMT2SkillDefinition>> Known;
		TWeakObjectPtr<const UMT2SkillDefinition>& Skill = Known.FindOrAdd(SkillVnum);
		if (!Skill.IsValid()) { Skill = UMT2SkillSet::FindSkillAcrossSets(SkillVnum); }
		return Skill.Get();
	}

	bool WearsLanguageRing(const AMT2PlayerState* State)
	{
		const AMT2PlayerCharacter* Character = State ? Cast<AMT2PlayerCharacter>(State->GetPawn()) : nullptr;
		return Character && Character->GetInventoryComponent()->GetWornUniqueItems().ContainsByPredicate(
			[](const UMT2ItemUniqueTemplate* Item) { return Item->bUnderstandsEveryLanguage; });
	}
}

bool MT2ForeignSpeech::IsUnderstoodByAll(const AMT2PlayerState* Speaker)
{
	return !Speaker || Speaker->IsAdmin() || WearsLanguageRing(Speaker);
}

int32 MT2ForeignSpeech::GetUnderstoodPercent(const AMT2PlayerState* Listener, EMT2Empire SpeakerEmpire)
{
	const UMT2GameplaySettings& Settings = UMT2GameplaySettings::Get();
	if (!Settings.bScrambleForeignSpeech || !Listener || SpeakerEmpire == EMT2Empire::None ||
		Listener->GetEmpire() == SpeakerEmpire || IsUnderstoodByAll(Listener))
	{
		return 100;
	}
	const int32 LanguageSkill = Settings.FirstLanguageSkillVnum + static_cast<int32>(SpeakerEmpire) - 1;
	const UMT2SkillComponent* Skills = Listener->GetSkillComponent();
	const int32 Level = Skills ? Skills->GetSkillLevel(LanguageSkill) : 0;
	const UMT2SkillDefinition* Definition = Level > 0 ? FindLanguageSkill(LanguageSkill) : nullptr;
	const float Power = Definition ? Definition->SkillPowerPercentByLevel.GetRichCurveConst()->Eval(Level) : 0.0f;
	return FMath::Clamp(Settings.ForeignSpeechBasePercent + FMath::FloorToInt(Power * Settings.ForeignSpeechPercentPerSkillPower), 0, 100);
}

FString MT2ForeignSpeech::Scramble(
	const FString& Text, EMT2Empire SpeakerEmpire, int32 UnderstoodPercent, FRandomStream& Random)
{
	const int32 Index = static_cast<int32>(SpeakerEmpire) - 1;
	if (UnderstoodPercent >= 100 || Index < 0 || Index >= UE_ARRAY_COUNT(Alphabets))
	{
		return Text;
	}
	static const TCHAR Symbols[] = {TEXT('#'), TEXT('$'), TEXT('&'), TEXT('*'), TEXT('%')};
	FString Result = Text;
	for (TCHAR& Letter : Result.GetCharArray())
	{
		if (Letter == TEXT('\0') || Random.RandRange(1, 100) <= UnderstoodPercent)
		{
			continue;
		}
		if (Letter >= TEXT('a') && Letter <= TEXT('z'))
		{
			Letter = Alphabets[Index][Letter - TEXT('a')];
		}
		else if (Letter >= TEXT('A') && Letter <= TEXT('Z'))
		{
			Letter = FChar::ToUpper(Alphabets[Index][Letter - TEXT('A')]);
		}
		else if (Letter >= 0x80)
		{
			// Letters outside the English alphabet become a random symbol, as in the original.
			Letter = Symbols[Random.RandHelper(UE_ARRAY_COUNT(Symbols))];
		}
	}
	return Result;
}

FString MT2ForeignSpeech::Translate(const FString& Text, EMT2Empire SpeakerEmpire, const AMT2PlayerState* Listener)
{
	FRandomStream Random(FMath::Rand());
	return Scramble(Text, SpeakerEmpire, GetUnderstoodPercent(Listener, SpeakerEmpire), Random);
}
