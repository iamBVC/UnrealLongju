/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "MT2MouseButtonSubsystem.generated.h"

// The two buttons a player can give another function. The middle one always turns the camera.
enum class EMT2MouseButton : uint8
{
	Left,
	Right,
	Count
};

UENUM()
enum class EMT2MouseFunction : uint8
{
	// Goes to what was clicked and strikes once, or for as long as the button is held.
	Attack,
	// Keeps striking until the target falls.
	AutoAttack,
	Camera,
	// Casts the skill chosen in the menu. Right button only.
	Skill
};

// What the mouse buttons do in the world. The choice is kept in GameUserSettings.ini ([MT2Mouse]), like the old
// client's mouse.cfg; a skill is only remembered until the next map or character, as it was there.
UCLASS()
class METIN2_API UMT2MouseButtonSubsystem : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	EMT2MouseFunction GetFunction(EMT2MouseButton Button) const { return Functions[static_cast<int32>(Button)]; }
	int32 GetSkillVnum() const { return SkillVnum; }

	// Whether the menu of the button offers the function.
	static bool IsOffered(EMT2MouseButton Button, EMT2MouseFunction Function);
	void SelectFunction(EMT2MouseButton Button, EMT2MouseFunction Function);
	void SelectSkill(int32 InSkillVnum);
	// Back to the saved choice; without a valid one the left button attacks and the right one turns the camera.
	void RestoreSaved();

	FSimpleMulticastDelegate OnChanged;

private:
	EMT2MouseFunction Functions[static_cast<int32>(EMT2MouseButton::Count)] = {EMT2MouseFunction::Attack, EMT2MouseFunction::Camera};
	int32 SkillVnum = 0;
};
