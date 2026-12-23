/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/


#include "Marriage/MT2MarriageTypes.h"

#include "Dom/JsonObject.h"

bool FMT2MarriageSnapshot::operator==(const FMT2MarriageSnapshot& Other) const
{
	return SpouseId == Other.SpouseId && SpouseName == Other.SpouseName && bMarried == Other.bMarried &&
		bSpouseOnline == Other.bSpouseOnline && bSpouseNear == Other.bSpouseNear && LovePercent == Other.LovePercent &&
		bWeddingMusic == Other.bWeddingMusic && bWeddingNight == Other.bWeddingNight;
}

int32 MT2MarriageRules::GetLovePercent(const FMT2Marriage& Marriage, int64 Now, bool bLovebirdFeather)
{
	// Legacy TMarriage::GetMarriagePoint.
	const int64 PointsPerDay = bLovebirdFeather ? 2 : 1;
	const int64 Limit = bLovebirdFeather ? 40 : 30;
	const int64 Days = FMath::Max<int64>(Now - Marriage.EngagedAt, 0) / 86400;
	return static_cast<int32>(FMath::Min<int64>(
		50 + FMath::Min(Days * PointsPerDay, Limit) + FMath::Min(Marriage.LovePoints / 1000000, Limit), 100));
}

int32 MT2MarriageRules::GetGrade(int32 LovePercent)
{
	return LovePercent < 65 ? 0 : LovePercent < 80 ? 1 : LovePercent < 100 ? 2 : 3;
}

int64 MT2MarriageRules::GetLovePointsForExperience(int64 Experience, int32 Level, bool bLovebirdFeather)
{
	if (Experience <= 0 || Level <= 0)
	{
		return 0;
	}
	return 2000 * Experience / Level / Level / 3 * (bLovebirdFeather ? 3 : 1);
}

void MT2MarriageRules::Write(const FMT2Marriage& Marriage, FJsonObject& Object)
{
	Object.SetStringField(TEXT("first_id"), Marriage.FirstId);
	Object.SetStringField(TEXT("second_id"), Marriage.SecondId);
	Object.SetStringField(TEXT("first_name"), Marriage.FirstName);
	Object.SetStringField(TEXT("second_name"), Marriage.SecondName);
	Object.SetNumberField(TEXT("love_points"), static_cast<double>(Marriage.LovePoints));
	Object.SetNumberField(TEXT("engaged_at"), static_cast<double>(Marriage.EngagedAt));
	Object.SetBoolField(TEXT("married"), Marriage.bMarried);
}

FMT2Marriage MT2MarriageRules::ReadMarriage(const FJsonObject& Object)
{
	FMT2Marriage Marriage;
	Object.TryGetStringField(TEXT("first_id"), Marriage.FirstId);
	Object.TryGetStringField(TEXT("second_id"), Marriage.SecondId);
	Object.TryGetStringField(TEXT("first_name"), Marriage.FirstName);
	Object.TryGetStringField(TEXT("second_name"), Marriage.SecondName);
	Object.TryGetNumberField(TEXT("love_points"), Marriage.LovePoints);
	Object.TryGetNumberField(TEXT("engaged_at"), Marriage.EngagedAt);
	Object.TryGetBoolField(TEXT("married"), Marriage.bMarried);
	return Marriage;
}

void MT2MarriageRules::Write(const FMT2Wedding& Wedding, FJsonObject& Object)
{
	Object.SetStringField(TEXT("first_id"), Wedding.FirstId);
	Object.SetStringField(TEXT("second_id"), Wedding.SecondId);
	Object.SetStringField(TEXT("first_name"), Wedding.FirstName);
	Object.SetStringField(TEXT("second_name"), Wedding.SecondName);
	Object.SetNumberField(TEXT("ends_at"), static_cast<double>(Wedding.EndsAt));
	TArray<TSharedPtr<FJsonValue>> Guests;
	for (const FMT2WeddingGuest& Guest : Wedding.Guests)
	{
		TSharedRef<FJsonObject> Value = MakeShared<FJsonObject>();
		Value->SetStringField(TEXT("id"), Guest.CharacterId);
		Value->SetNumberField(TEXT("map"), Guest.ReturnMapIndex);
		Value->SetNumberField(TEXT("x"), Guest.ReturnPosition.X);
		Value->SetNumberField(TEXT("y"), Guest.ReturnPosition.Y);
		Guests.Add(MakeShared<FJsonValueObject>(Value));
	}
	Object.SetArrayField(TEXT("guests"), Guests);
}

FMT2Wedding MT2MarriageRules::ReadWedding(const FJsonObject& Object)
{
	FMT2Wedding Wedding;
	Object.TryGetStringField(TEXT("first_id"), Wedding.FirstId);
	Object.TryGetStringField(TEXT("second_id"), Wedding.SecondId);
	Object.TryGetStringField(TEXT("first_name"), Wedding.FirstName);
	Object.TryGetStringField(TEXT("second_name"), Wedding.SecondName);
	Object.TryGetNumberField(TEXT("ends_at"), Wedding.EndsAt);
	const TArray<TSharedPtr<FJsonValue>>* Guests = nullptr;
	if (Object.TryGetArrayField(TEXT("guests"), Guests))
	{
		for (const TSharedPtr<FJsonValue>& Value : *Guests)
		{
			const TSharedPtr<FJsonObject>* Entry = nullptr;
			if (!Value.IsValid() || !Value->TryGetObject(Entry))
			{
				continue;
			}
			FMT2WeddingGuest& Guest = Wedding.Guests.AddDefaulted_GetRef();
			(*Entry)->TryGetStringField(TEXT("id"), Guest.CharacterId);
			(*Entry)->TryGetNumberField(TEXT("map"), Guest.ReturnMapIndex);
			(*Entry)->TryGetNumberField(TEXT("x"), Guest.ReturnPosition.X);
			(*Entry)->TryGetNumberField(TEXT("y"), Guest.ReturnPosition.Y);
		}
	}
	return Wedding;
}
