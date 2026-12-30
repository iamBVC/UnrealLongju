/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "CoreMinimal.h"
#include "Skills/MT2SkillTypes.h"
#include "UI/MT2UserWidget.h"
#include "MT2SkillPageWidget.generated.h"

class UMT2AtlasButton;
class UMT2SkillComponent;
class UMT2SkillSlotWidget;
class UTextBlock;
class AMT2PlayerState;

// The character window's skill page (uiscript/characterwindow.py Skill_Page): the skill groups and points, 8 active
// skills x 3 mastery grades (or the horse skills on the riding tab), and the support skills below. The cells are called
// ActiveSlot00 to ActiveSlot23, skill by skill, and SupportSlot00 to SupportSlot11.
UCLASS(Abstract)
class METIN2_API UMT2SkillPageWidget : public UMT2UserWidget
{
	GENERATED_BODY()

public:
	void RefreshSkills();

protected:
	virtual void NativeOnInitialized() override;
#if WITH_EDITOR
	virtual void ValidateCompiledWidgetTree(const UWidgetTree& BlueprintWidgetTree, class IWidgetCompilerLog& CompileLog) const override;
#endif
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	UFUNCTION() void HandleGroup1Clicked();
	UFUNCTION() void HandleGroup2Clicked();
	UFUNCTION() void HandleSkillLevelsChanged();
	UFUNCTION() void HandleSkillGroupChanged(EMT2SkillGroup NewSkillGroup);
	UFUNCTION() void HandleSkillPointsChanged(int32 OldPoints, int32 NewPoints);
	UFUNCTION() void HandleSlotPlusClicked(int32 SkillVnum);
	UFUNCTION() void HandleSlotClicked(int32 SkillVnum);
	UFUNCTION() void HandleSlotRightClicked(int32 SkillVnum);

	void BindSkillComponent();
	void UnbindSkillComponent();
	UMT2SkillComponent* GetSkillComponent() const;
	AMT2PlayerState* GetOwningMT2PlayerState() const;
	void SelectGroup(EMT2SkillGroup Group);
	// The two bar buttons choose the skill group first, then switch between its skills and the riding page.
	void HandleBarButton(EMT2SkillGroup Group, bool bInHorsePage);
	void SelectPage(bool bInHorsePage);

	UPROPERTY(meta = (BindWidget)) TObjectPtr<UTextBlock> GroupNameText;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UMT2AtlasButton> GroupButton1;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UMT2AtlasButton> GroupButton2;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UTextBlock> GroupButton1Text;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UTextBlock> GroupButton2Text;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UTextBlock> ActivePointsText;

	// [skill 0..7][grade 0..2] - the 24 active cells of the old board.
	UPROPERTY(Transient) TArray<TObjectPtr<UMT2SkillSlotWidget>> ActiveSlots;
	// 6x2 support cells (start index 101 in the old layout).
	UPROPERTY(Transient) TArray<TObjectPtr<UMT2SkillSlotWidget>> SupportSlots;

	bool bHorsePage = false;

	TWeakObjectPtr<UMT2SkillComponent> BoundSkillComponent;
	TWeakObjectPtr<AMT2PlayerState> BoundPlayerState;

	static constexpr int32 ActiveSkillRows = 8;
	static constexpr int32 GradeCount = 3;
	static constexpr int32 SupportSlotCount = 12;
};
