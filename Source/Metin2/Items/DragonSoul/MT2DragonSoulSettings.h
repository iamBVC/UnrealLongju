/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Items/DragonSoul/MT2DragonSoulTypes.h"
#include "Items/Types/MT2ItemBonusTypes.h"
#include "MT2DragonSoulSettings.generated.h"

class UMT2ItemTemplate;

USTRUCT()
struct METIN2_API FMT2DragonSoulBonusOption
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, config, Category = "Bonus")
	FMT2ItemApply Bonus;

	// Relative to the other options of the same type.
	UPROPERTY(EditAnywhere, config, Category = "Bonus", meta = (ClampMin = "0"))
	float Weight = 10.0f;
};

// Values are those of a stone whose power is 100%.
USTRUCT()
struct METIN2_API FMT2DragonSoulTypeRules
{
	GENERATED_BODY()

	// Given in this order; the grade decides how many.
	UPROPERTY(EditAnywhere, config, Category = "Bonuses")
	TArray<FMT2ItemApply> BasicBonuses;

	UPROPERTY(EditAnywhere, config, Category = "Bonuses")
	TArray<FMT2DragonSoulBonusOption> AdditionalBonuses;
};

USTRUCT()
struct METIN2_API FMT2DragonSoulStepRules
{
	GENERATED_BODY()

	// Index = strength. A missing or zero entry means that the strength cannot be reached.
	UPROPERTY(EditAnywhere, config, Category = "Power")
	TArray<float> PowerPercentByStrength;
};

USTRUCT()
struct METIN2_API FMT2DragonSoulCombineRules
{
	GENERATED_BODY()

	// Zero: stones of this kind cannot be combined.
	UPROPERTY(EditAnywhere, config, Category = "Combine", meta = (ClampMin = "0", ClampMax = "15"))
	int32 RequiredStones = 0;

	UPROPERTY(EditAnywhere, config, Category = "Combine", meta = (ClampMin = "0"))
	int32 Fee = 0;

	// Index = resulting grade or step.
	UPROPERTY(EditAnywhere, config, Category = "Combine")
	TArray<float> ResultWeights;
};

USTRUCT()
struct METIN2_API FMT2DragonHeartOutcome
{
	GENERATED_BODY()

	// Share of a stone's full duration held by the heart. Zero: the extraction fails.
	UPROPERTY(EditAnywhere, config, Category = "Heart", meta = (ClampMin = "0", ClampMax = "100", Units = "Percent"))
	float ChargePercent = 0.0f;

	UPROPERTY(EditAnywhere, config, Category = "Heart", meta = (ClampMin = "0"))
	float Weight = 0.0f;
};

USTRUCT()
struct METIN2_API FMT2DragonSoulGradeRules
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, config, Category = "Bonuses", meta = (ClampMin = "0"))
	int32 BasicBonusCount = 1;

	UPROPERTY(EditAnywhere, config, Category = "Bonuses", meta = (ClampMin = "0", ClampMax = "3"))
	int32 MinimumAdditionalBonuses = 0;

	UPROPERTY(EditAnywhere, config, Category = "Bonuses", meta = (ClampMin = "0", ClampMax = "3"))
	int32 MaximumAdditionalBonuses = 0;

	// Index = step.
	UPROPERTY(EditAnywhere, config, Category = "Power")
	TArray<FMT2DragonSoulStepRules> Steps;

	UPROPERTY(EditAnywhere, config, Category = "Combine")
	FMT2DragonSoulCombineRules Combine;

	// Chance to take a stone out of a set in one piece.
	UPROPERTY(EditAnywhere, config, Category = "Extraction", meta = (ClampMin = "0", ClampMax = "100", Units = "Percent"))
	float RemovalChance = 0.0f;

	UPROPERTY(EditAnywhere, config, Category = "Extraction")
	TArray<FMT2DragonHeartOutcome> HeartOutcomes;
};

USTRUCT()
struct METIN2_API FMT2DragonSoulStrengthRules
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, config, Category = "Strength", meta = (ClampMin = "0"))
	int32 Fee = 0;

	// Index = strength before the attempt.
	UPROPERTY(EditAnywhere, config, Category = "Strength")
	TArray<float> ChanceByStrength;
};

// Rules of the Dragon Soul system. The defaults are the original dragon_soul_table.txt.
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Dragon Souls"))
class METIN2_API UMT2DragonSoulSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UMT2DragonSoulSettings();
	virtual FName GetCategoryName() const override { return TEXT("Metin2"); }
	static const UMT2DragonSoulSettings& Get() { return *GetDefault<UMT2DragonSoulSettings>(); }

	// Percentage of the full bonus values; zero when no such stone exists.
	float GetPowerPercent(const FMT2DragonSoulKey& Key) const;
	// Attributes of a newly created stone.
	TArray<FMT2ItemBonus> RollBonuses(const FMT2DragonSoulKey& Key) const;
	// The same attributes with the values that fit another strength.
	TArray<FMT2ItemBonus> RescaleBonuses(const TArray<FMT2ItemBonus>& Bonuses, const FMT2DragonSoulKey& Key) const;
	bool NeedsQualification(int32 CrateVnum) const;

	// Index = Dragon Soul type: white, fire, wind, iron, thunder, black.
	UPROPERTY(EditAnywhere, config, Category = "Stones")
	TArray<FMT2DragonSoulTypeRules> Types;

	// Index = EMT2DragonSoulGrade.
	UPROPERTY(EditAnywhere, config, Category = "Stones")
	TArray<FMT2DragonSoulGradeRules> Grades;

	// Index = step of the combined stones.
	UPROPERTY(EditAnywhere, config, Category = "Refinement")
	TArray<FMT2DragonSoulCombineRules> StepCombine;

	UPROPERTY(EditAnywhere, config, Category = "Refinement")
	FMT2DragonSoulStrengthRules NormalBean;
	UPROPERTY(EditAnywhere, config, Category = "Refinement")
	FMT2DragonSoulStrengthRules BlessedBean;
	UPROPERTY(EditAnywhere, config, Category = "Refinement")
	FMT2DragonSoulStrengthRules HolyBean;

	// Left behind by a stone that breaks while it is taken out of a set.
	UPROPERTY(EditAnywhere, config, Category = "Extraction")
	TSoftClassPtr<UMT2ItemTemplate> BrokenStoneItem = TSoftClassPtr<UMT2ItemTemplate>(
		FSoftObjectPath(TEXT("/Game/Items/Blueprints/BP_Item_30270.BP_Item_30270_C")));

	UPROPERTY(EditAnywhere, config, Category = "Extraction")
	TSoftClassPtr<UMT2ItemTemplate> DragonHeartItem = TSoftClassPtr<UMT2ItemTemplate>(
		FSoftObjectPath(TEXT("/Game/Items/Blueprints/BP_Item_100000.BP_Item_100000_C")));

	// Vnum ranges (first and last) of the crates that only qualified characters can open.
	UPROPERTY(EditAnywhere, config, Category = "Qualification")
	TArray<FIntPoint> QualifiedCrates = {FIntPoint(50255, 50260), FIntPoint(51501, 51999)};

	// The refinement window closes when the player walks this far from the NPC.
	UPROPERTY(EditAnywhere, config, Category = "Refinement", meta = (ClampMin = "0", Units = "cm"))
	float RefineDistance = 1000.0f;
};
