/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "Items/DragonSoul/MT2DragonSoulSettings.h"

namespace
{
	using EBonus = EMT2ItemBonusType;

	FMT2ItemApply MakeBonus(EBonus Type, int32 Value)
	{
		FMT2ItemApply Bonus;
		Bonus.Type = Type;
		Bonus.Value = Value;
		return Bonus;
	}

	FMT2DragonSoulTypeRules MakeType(std::initializer_list<FMT2ItemApply> Basic, std::initializer_list<FMT2ItemApply> Additional)
	{
		FMT2DragonSoulTypeRules Rules;
		Rules.BasicBonuses = Basic;
		for (const FMT2ItemApply& Bonus : Additional) { Rules.AdditionalBonuses.AddDefaulted_GetRef().Bonus = Bonus; }
		return Rules;
	}

	FMT2DragonSoulCombineRules MakeCombine(int32 Stones, int32 Fee, std::initializer_list<float> Weights)
	{
		FMT2DragonSoulCombineRules Rules;
		Rules.RequiredStones = Stones;
		Rules.Fee = Fee;
		Rules.ResultWeights = Weights;
		return Rules;
	}

	FMT2DragonSoulGradeRules MakeGrade(int32 BasicCount, int32 MaximumAdditional,
		std::initializer_list<TArray<float>> Power, const FMT2DragonSoulCombineRules& Combine,
		float RemovalChance, const TArray<float>& HeartWeights)
	{
		static constexpr float Charges[] = {0.0f, 5.0f, 15.0f, 30.0f, 50.0f};
		FMT2DragonSoulGradeRules Rules;
		Rules.BasicBonusCount = BasicCount;
		Rules.MaximumAdditionalBonuses = MaximumAdditional;
		for (const TArray<float>& Step : Power) { Rules.Steps.AddDefaulted_GetRef().PowerPercentByStrength = Step; }
		Rules.Combine = Combine;
		Rules.RemovalChance = RemovalChance;
		for (int32 Index = 0; Index < HeartWeights.Num(); ++Index)
		{
			FMT2DragonHeartOutcome& Outcome = Rules.HeartOutcomes.AddDefaulted_GetRef();
			Outcome.ChargePercent = Charges[Index];
			Outcome.Weight = HeartWeights[Index];
		}
		return Rules;
	}

	FMT2DragonSoulStrengthRules MakeBean(int32 Fee, std::initializer_list<float> Chances)
	{
		FMT2DragonSoulStrengthRules Rules;
		Rules.Fee = Fee;
		Rules.ChanceByStrength = Chances;
		return Rules;
	}

	// The original subtracts a little before rounding up so that exact results stay exact.
	int32 ScaleBonus(int32 FullValue, float PowerPercent)
	{
		return FMath::CeilToInt32(FullValue * PowerPercent / 100.0f - 0.01f);
	}
}

UMT2DragonSoulSettings::UMT2DragonSoulSettings()
{
	Types = {
		MakeType({MakeBonus(EBonus::Intelligence, 10), MakeBonus(EBonus::IceResistance, 10)},
			{MakeBonus(EBonus::MagicAttackValue, 15), MakeBonus(EBonus::MagicDefenseValue, 15),
			MakeBonus(EBonus::SkillDamage, 15), MakeBonus(EBonus::SkillDamageResistance, 15)}),
		MakeType({MakeBonus(EBonus::Strength, 10), MakeBonus(EBonus::FireResistance, 10)},
			{MakeBonus(EBonus::AttackValue, 300), MakeBonus(EBonus::DefenseBonus, 200),
			MakeBonus(EBonus::AverageDamage, 15), MakeBonus(EBonus::AverageDamageResistance, 15)}),
		MakeType({MakeBonus(EBonus::MaxSP, 500), MakeBonus(EBonus::WindResistance, 10)},
			{MakeBonus(EBonus::MaxHP, 3000), MakeBonus(EBonus::HPRegeneration, 10), MakeBonus(EBonus::StealHP, 10),
			MakeBonus(EBonus::RecoverHPOnKill, 5), MakeBonus(EBonus::MaxHPPercent, 20)}),
		MakeType({MakeBonus(EBonus::Dexterity, 10), MakeBonus(EBonus::EarthResistance, 10)},
			{MakeBonus(EBonus::StrongAgainstWarrior, 15), MakeBonus(EBonus::StrongAgainstAssassin, 15),
			MakeBonus(EBonus::StrongAgainstSura, 15), MakeBonus(EBonus::StrongAgainstShaman, 15),
			MakeBonus(EBonus::WarriorResistance, 15), MakeBonus(EBonus::AssassinResistance, 15),
			MakeBonus(EBonus::SuraResistance, 15), MakeBonus(EBonus::ShamanResistance, 15)}),
		MakeType({MakeBonus(EBonus::MaxHP, 1500), MakeBonus(EBonus::LightningResistance, 10)},
			{MakeBonus(EBonus::MaxSP, 1500), MakeBonus(EBonus::SPRegeneration, 10), MakeBonus(EBonus::StealSP, 10),
			MakeBonus(EBonus::RecoverSPOnKill, 5), MakeBonus(EBonus::MaxSPPercent, 20)}),
		MakeType({MakeBonus(EBonus::Constitution, 10), MakeBonus(EBonus::DarkResistance, 10)},
			{MakeBonus(EBonus::BlockChance, 10), MakeBonus(EBonus::DodgeChance, 10), MakeBonus(EBonus::ReflectMelee, 10),
			MakeBonus(EBonus::AntiCriticalChance, 10), MakeBonus(EBonus::AntiPenetratingChance, 10)})
	};

	Grades = {
		MakeGrade(1, 0, {{1, 2, 3}, {2, 3, 4}, {3, 4, 5, 6}, {4, 5, 6, 7}, {5, 6, 7, 8, 10}},
			MakeCombine(15, 30000, {70, 25, 5, 0, 0}), 50, {50, 35, 12, 2, 1}),
		MakeGrade(1, 1, {{3, 4, 5, 6}, {4, 5, 6, 8}, {5, 6, 8, 10}, {6, 8, 10, 12, 15}, {8, 10, 12, 15, 20}},
			MakeCombine(10, 50000, {25, 70, 5, 0, 0}), 40, {35, 40, 20, 4, 1}),
		MakeGrade(1, 2, {{6, 7, 9, 11, 15}, {7, 9, 11, 15, 20}, {9, 11, 15, 20, 25}, {11, 15, 20, 25, 30}, {15, 20, 25, 30, 40}},
			MakeCombine(5, 70000, {8, 15, 75, 2, 0}), 30, {20, 35, 30, 12, 3}),
		MakeGrade(2, 2, {{10, 12, 15, 18, 20}, {12, 15, 18, 20, 25}, {15, 18, 20, 25, 35}, {18, 20, 25, 35, 40}, {20, 25, 35, 40, 60, 80}},
			MakeCombine(3, 100000, {2, 3, 8, 85, 2}), 30, {15, 30, 35, 15, 5}),
		MakeGrade(2, 3, {{30, 35, 40, 45, 50}, {35, 40, 45, 50, 55}, {40, 45, 50, 55, 65}, {45, 50, 55, 65, 75, 90}, {50, 55, 65, 75, 90, 105, 120}},
			FMT2DragonSoulCombineRules(), 20, {10, 20, 40, 20, 10})
	};

	StepCombine = {
		MakeCombine(4, 20000, {70, 25, 5, 0, 0}),
		MakeCombine(3, 30000, {25, 70, 5, 0, 0}),
		MakeCombine(2, 40000, {10, 20, 80, 1, 0}),
		MakeCombine(1, 50000, {2, 3, 5, 89, 1}),
		FMT2DragonSoulCombineRules()
	};

	NormalBean = MakeBean(10000, {100, 80, 70, 50, 30, 20});
	BlessedBean = MakeBean(20000, {100, 88, 77, 55, 33, 22});
	HolyBean = MakeBean(30000, {100, 90, 80, 60, 40, 30});
}

float UMT2DragonSoulSettings::GetPowerPercent(const FMT2DragonSoulKey& Key) const
{
	if (!Key.IsValid() || !Grades.IsValidIndex(Key.Grade) || !Grades[Key.Grade].Steps.IsValidIndex(Key.Step)) { return 0.0f; }
	const TArray<float>& Power = Grades[Key.Grade].Steps[Key.Step].PowerPercentByStrength;
	return Power.IsValidIndex(Key.Strength) ? Power[Key.Strength] : 0.0f;
}

TArray<FMT2ItemBonus> UMT2DragonSoulSettings::RollBonuses(const FMT2DragonSoulKey& Key) const
{
	TArray<FMT2ItemBonus> Result;
	const float Power = GetPowerPercent(Key);
	if (Power <= 0.0f || !Types.IsValidIndex(Key.Type)) { return Result; }
	const FMT2DragonSoulTypeRules& Type = Types[Key.Type];
	const FMT2DragonSoulGradeRules& Grade = Grades[Key.Grade];
	auto Add = [&Result, Power](const FMT2ItemApply& Bonus)
	{
		FMT2ItemBonus& Added = Result.AddDefaulted_GetRef();
		Added.Type = Bonus.Type;
		Added.Value = ScaleBonus(Bonus.Value, Power);
	};
	for (int32 Index = 0; Index < FMath::Min(Grade.BasicBonusCount, Type.BasicBonuses.Num()); ++Index)
	{
		Add(Type.BasicBonuses[Index]);
	}
	TArray<FMT2DragonSoulBonusOption> Options = Type.AdditionalBonuses;
	const int32 AdditionalCount = FMath::RandRange(Grade.MinimumAdditionalBonuses,
		FMath::Max(Grade.MinimumAdditionalBonuses, Grade.MaximumAdditionalBonuses));
	for (int32 Added = 0; Added < AdditionalCount; ++Added)
	{
		float Total = 0.0f;
		for (const FMT2DragonSoulBonusOption& Option : Options) { Total += Option.Weight; }
		if (Total <= 0.0f) { break; }
		float Roll = FMath::FRand() * Total;
		int32 Chosen = INDEX_NONE;
		for (int32 Index = 0; Index < Options.Num(); ++Index)
		{
			if (Options[Index].Weight <= 0.0f) { continue; }
			Chosen = Index;
			Roll -= Options[Index].Weight;
			if (Roll < 0.0f) { break; }
		}
		Add(Options[Chosen].Bonus);
		Options.RemoveAt(Chosen);
	}
	return Result;
}

TArray<FMT2ItemBonus> UMT2DragonSoulSettings::RescaleBonuses(
	const TArray<FMT2ItemBonus>& Bonuses, const FMT2DragonSoulKey& Key) const
{
	TArray<FMT2ItemBonus> Result = Bonuses;
	const float Power = GetPowerPercent(Key);
	if (Power <= 0.0f || !Types.IsValidIndex(Key.Type)) { return Result; }
	for (FMT2ItemBonus& Bonus : Result)
	{
		const FMT2ItemApply* Full = Types[Key.Type].BasicBonuses.FindByPredicate(
			[&Bonus](const FMT2ItemApply& Entry) { return Entry.Type == Bonus.Type; });
		if (!Full)
		{
			const FMT2DragonSoulBonusOption* Option = Types[Key.Type].AdditionalBonuses.FindByPredicate(
				[&Bonus](const FMT2DragonSoulBonusOption& Entry) { return Entry.Bonus.Type == Bonus.Type; });
			Full = Option ? &Option->Bonus : nullptr;
		}
		if (Full) { Bonus.Value = ScaleBonus(Full->Value, Power); }
	}
	return Result;
}

bool UMT2DragonSoulSettings::NeedsQualification(int32 CrateVnum) const
{
	return QualifiedCrates.ContainsByPredicate([CrateVnum](const FIntPoint& Range)
		{ return CrateVnum >= Range.X && CrateVnum <= Range.Y; });
}
