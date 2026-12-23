/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/


#pragma once

#include "CoreMinimal.h"
#include "MT2MarriageTypes.generated.h"

class FJsonObject;

// Bonuses of the couple jewels. They only work against monsters, never between players.
UENUM(BlueprintType)
enum class EMT2MarriageBonus : uint8
{
	None,
	PenetratingChance UMETA(DisplayName = "Penetrating Chance (percent)"),
	Experience UMETA(DisplayName = "Experience (percent)"),
	CriticalChance UMETA(DisplayName = "Critical Chance (percent)"),
	DamageTaken UMETA(DisplayName = "Damage Taken (percent, negative reduces)"),
	Attack UMETA(DisplayName = "Attack Value"),
	Defense UMETA(DisplayName = "Defense")
};

// One couple. It starts as an engagement; without a wedding ceremony it ends with the wedding party.
struct METIN2_API FMT2Marriage
{
	FString FirstId;
	FString SecondId;
	FString FirstName;
	FString SecondName;
	int64 LovePoints = 0;
	// Unix time of the engagement, from which the couple's days together are counted.
	int64 EngagedAt = 0;
	bool bMarried = false;

	bool IsValid() const { return !FirstId.IsEmpty() && !SecondId.IsEmpty(); }
	const FString& GetSpouseId(const FString& CharacterId) const { return CharacterId == FirstId ? SecondId : FirstId; }
	const FString& GetSpouseName(const FString& CharacterId) const { return CharacterId == FirstId ? SecondName : FirstName; }
};

// Everyone admitted to a wedding party, with the place to go back to (global coordinates).
struct METIN2_API FMT2WeddingGuest
{
	FString CharacterId;
	int32 ReturnMapIndex = 0;
	FVector2D ReturnPosition = FVector2D::ZeroVector;
};

struct METIN2_API FMT2Wedding
{
	FString FirstId;
	FString SecondId;
	FString FirstName;
	FString SecondName;
	int64 EndsAt = 0;
	TArray<FMT2WeddingGuest> Guests;

	bool IsCouple(const FString& CharacterId) const { return CharacterId == FirstId || CharacterId == SecondId; }
	bool IsGuest(const FString& CharacterId) const
	{
		return Guests.ContainsByPredicate([&](const FMT2WeddingGuest& Guest) { return Guest.CharacterId == CharacterId; });
	}
};

// What the owning client knows about its marriage and the wedding party it attends.
USTRUCT(BlueprintType)
struct METIN2_API FMT2MarriageSnapshot
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Marriage") FString SpouseId;
	UPROPERTY(BlueprintReadOnly, Category = "Marriage") FString SpouseName;
	UPROPERTY(BlueprintReadOnly, Category = "Marriage") bool bMarried = false;
	UPROPERTY(BlueprintReadOnly, Category = "Marriage") bool bSpouseOnline = false;
	// On the same map: the heart is shown and shared fights bring love points.
	UPROPERTY(BlueprintReadOnly, Category = "Marriage") bool bSpouseNear = false;
	UPROPERTY(BlueprintReadOnly, Category = "Marriage") int32 LovePercent = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Marriage") bool bWeddingMusic = false;
	UPROPERTY(BlueprintReadOnly, Category = "Marriage") bool bWeddingNight = false;

	bool operator==(const FMT2MarriageSnapshot& Other) const;
	bool operator!=(const FMT2MarriageSnapshot& Other) const { return !(*this == Other); }
};

namespace MT2MarriageRules
{
	constexpr int64 MaximumLovePoints = 2000000000;

	// 50 for being married, up to 30 for the days together and up to 30 for love points, 100 at most.
	// A worn Lovebird Feather doubles both speeds and raises both limits to 40.
	METIN2_API int32 GetLovePercent(const FMT2Marriage& Marriage, int64 Now, bool bLovebirdFeather);
	// 0 below 65 percent, 1 below 80, 2 below 100, 3 at 100.
	METIN2_API int32 GetGrade(int32 LovePercent);
	METIN2_API int64 GetLovePointsForExperience(int64 Experience, int32 Level, bool bLovebirdFeather);

	METIN2_API void Write(const FMT2Marriage& Marriage, FJsonObject& Object);
	METIN2_API FMT2Marriage ReadMarriage(const FJsonObject& Object);
	METIN2_API void Write(const FMT2Wedding& Wedding, FJsonObject& Object);
	METIN2_API FMT2Wedding ReadWedding(const FJsonObject& Object);
}
