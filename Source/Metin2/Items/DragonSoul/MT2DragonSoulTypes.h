/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "CoreMinimal.h"
#include "Items/Types/MT2ItemInstanceData.h"
#include "MT2DragonSoulTypes.generated.h"

UENUM(BlueprintType)
enum class EMT2DragonSoulGrade : uint8
{
	Normal, Brilliant, Rare, Ancient, Legendary
};

UENUM(BlueprintType)
enum class EMT2DragonSoulRefineKind : uint8
{
	// Several stones of one type and grade: the result can have a better grade.
	Grade,
	// Several stones of one type, grade and step: the result can have a better step.
	Step,
	// One stone and one refining bean: one strength level up or down.
	Strength
};

// What a Dragon Soul vnum spells out: TTGSRx is type, grade, step and strength.
struct METIN2_API FMT2DragonSoulKey
{
	static constexpr int32 TypeCount = 6;
	static constexpr int32 GradeCount = 5;
	static constexpr int32 StepCount = 5;
	static constexpr int32 StrengthCount = 7;

	int32 Type = INDEX_NONE;
	int32 Grade = 0;
	int32 Step = 0;
	int32 Strength = 0;

	static FMT2DragonSoulKey FromVnum(int32 Vnum);
	int32 ToVnum() const;
	bool IsValid() const;
};

// One stone in the Dragon Soul bag. The bag is sparse: almost all of its cells are usually empty.
USTRUCT(BlueprintType)
struct METIN2_API FMT2DragonSoulStone
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Dragon Soul")
	int32 Cell = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly, Category = "Dragon Soul")
	FMT2ItemSlot Item;
};
