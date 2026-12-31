/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "CoreMinimal.h"
#include "UI/MT2UserWidget.h"
#include "MT2MouseButtonMenuWidget.generated.h"

enum class EMT2MouseButton : uint8;
enum class EMT2MouseFunction : uint8;
class UMT2AtlasButton;
class UMT2MouseButtonSubsystem;
class UMT2SkillSlotWidget;

// The menus above the two mouse buttons of the taskbar (MouseButtonWindow.py, RightMouseButtonWindow.py) and the
// skills that can be put on the right one. Their places, pictures and tooltips belong to the Blueprint; the taskbar
// button takes over the picture and the tooltip of the chosen entry.
UCLASS(Abstract)
class METIN2_API UMT2MouseButtonMenuWidget : public UMT2UserWidget
{
	GENERATED_BODY()

public:
	void ToggleMenu(EMT2MouseButton Button);
	// The menu entry of a function; none for a skill, or when the button does not offer it.
	const UMT2AtlasButton* GetEntry(EMT2MouseButton Button, EMT2MouseFunction Function) const;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
#if WITH_EDITOR
	virtual void ValidateCompiledWidgetTree(const UWidgetTree& BlueprintWidgetTree, class IWidgetCompilerLog& CompileLog) const override;
#endif

private:
	UFUNCTION() void HandleLeftAttack();
	UFUNCTION() void HandleLeftAutoAttack();
	UFUNCTION() void HandleLeftCamera();
	UFUNCTION() void HandleRightAttack();
	UFUNCTION() void HandleRightCamera();
	UFUNCTION() void HandleSkillClicked(int32 SkillVnum);

	UMT2MouseButtonSubsystem* GetMouseButtons() const;
	void Choose(EMT2MouseButton Button, EMT2MouseFunction Function);
	void RefreshSkills();

	// A job teaches six skills at most.
	static constexpr int32 SkillSlotCount = 6;

	UPROPERTY(meta = (BindWidget)) TObjectPtr<UWidget> LeftMenu;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UMT2AtlasButton> LeftAttackButton;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UMT2AtlasButton> LeftAutoAttackButton;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UMT2AtlasButton> LeftCameraButton;
	// Holds the skills too: SkillSlot00 to SkillSlot05.
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UWidget> RightMenu;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UMT2AtlasButton> RightAttackButton;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UMT2AtlasButton> RightCameraButton;
	// Lies over the right button while Ctrl makes it turn the camera instead of casting the skill.
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UWidget> CameraHint;
	UPROPERTY(Transient) TArray<TObjectPtr<UMT2SkillSlotWidget>> SkillSlots;
};
