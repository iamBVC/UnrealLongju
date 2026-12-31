/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "Input/MT2MouseButtonSubsystem.h"

#include "Misc/ConfigCacheIni.h"

namespace
{
	const TCHAR* const MouseConfigSection = TEXT("MT2Mouse");
	const TCHAR* const MouseConfigKeys[] = {TEXT("LeftButton"), TEXT("RightButton")};
	static_assert(UE_ARRAY_COUNT(MouseConfigKeys) == static_cast<int32>(EMT2MouseButton::Count));
}

void UMT2MouseButtonSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	RestoreSaved();
}

bool UMT2MouseButtonSubsystem::IsOffered(EMT2MouseButton Button, EMT2MouseFunction Function)
{
	switch (Function)
	{
	case EMT2MouseFunction::Attack:
	case EMT2MouseFunction::Camera: return true;
	case EMT2MouseFunction::AutoAttack: return Button == EMT2MouseButton::Left;
	default: return false;
	}
}

void UMT2MouseButtonSubsystem::RestoreSaved()
{
	Functions[static_cast<int32>(EMT2MouseButton::Left)] = EMT2MouseFunction::Attack;
	Functions[static_cast<int32>(EMT2MouseButton::Right)] = EMT2MouseFunction::Camera;
	SkillVnum = 0;
	for (int32 Index = 0; GConfig && Index < static_cast<int32>(EMT2MouseButton::Count); ++Index)
	{
		FString Saved;
		GConfig->GetString(MouseConfigSection, MouseConfigKeys[Index], Saved, GGameUserSettingsIni);
		const int64 Value = StaticEnum<EMT2MouseFunction>()->GetValueByNameString(Saved);
		if (Value != INDEX_NONE && IsOffered(static_cast<EMT2MouseButton>(Index), static_cast<EMT2MouseFunction>(Value)))
		{
			Functions[Index] = static_cast<EMT2MouseFunction>(Value);
		}
	}
	OnChanged.Broadcast();
}

void UMT2MouseButtonSubsystem::SelectFunction(EMT2MouseButton Button, EMT2MouseFunction Function)
{
	if (!IsOffered(Button, Function)) { return; }
	const int32 Index = static_cast<int32>(Button);
	Functions[Index] = Function;
	if (GConfig)
	{
		GConfig->SetString(MouseConfigSection, MouseConfigKeys[Index],
			*StaticEnum<EMT2MouseFunction>()->GetNameStringByValue(static_cast<int64>(Function)), GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
	OnChanged.Broadcast();
}

void UMT2MouseButtonSubsystem::SelectSkill(int32 InSkillVnum)
{
	if (InSkillVnum <= 0) { return; }
	SkillVnum = InSkillVnum;
	Functions[static_cast<int32>(EMT2MouseButton::Right)] = EMT2MouseFunction::Skill;
	OnChanged.Broadcast();
}
