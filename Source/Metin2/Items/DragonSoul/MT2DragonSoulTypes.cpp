/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "Items/DragonSoul/MT2DragonSoulTypes.h"

namespace
{
	constexpr int32 FirstLegacyType = 11;
}

FMT2DragonSoulKey FMT2DragonSoulKey::FromVnum(int32 Vnum)
{
	FMT2DragonSoulKey Key;
	Key.Type = Vnum / 10000 - FirstLegacyType;
	Key.Grade = Vnum / 1000 % 10;
	Key.Step = Vnum / 100 % 10;
	Key.Strength = Vnum / 10 % 10;
	return Key;
}

int32 FMT2DragonSoulKey::ToVnum() const
{
	return IsValid() ? (Type + FirstLegacyType) * 10000 + Grade * 1000 + Step * 100 + Strength * 10 : 0;
}

bool FMT2DragonSoulKey::IsValid() const
{
	return Type >= 0 && Type < TypeCount && Grade >= 0 && Grade < GradeCount &&
		Step >= 0 && Step < StepCount && Strength >= 0 && Strength < StrengthCount;
}
