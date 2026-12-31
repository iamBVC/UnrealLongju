/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "CoreMinimal.h"
#include "Stats/MT2StatTypes.h"
#include "UI/MT2UserWidget.h"
#include "MT2SkillSlotWidget.generated.h"

class UButton;
class UMT2AtlasImage;
class UMT2CombatStatsComponent;
class UMT2PrimaryStatsComponent;
class UMT2SkillDefinition;
class UMT2SkillTooltipWidget;
class UMT2SlotEffectWidget;
class UProgressBar;
class UTextBlock;
class UWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMT2SkillSlotClickedSignature, int32, SkillVnum);

// slot_cover_button of the old client: the gold frame over a usable skill, or the shut lid over a grade not reached.
enum class EMT2SlotCover : uint8 { None, Frame, Closed };

// One 32x32 skill cell of the character window: slot background, atlas icon, level count text
// bottom-right, and a plus button shown when the skill can be leveled - the old CSlotWindow cell.
UCLASS(Abstract)
class METIN2_API UMT2SkillSlotWidget : public UMT2UserWidget
{
	GENERATED_BODY()

public:
	// Grade = which mastery column this cell represents (0 Normal, 1 Master, 2 Grand Master).
	void SetSkill(const UMT2SkillDefinition* Definition, int32 Grade);
	// The skill as the player has it: the icon of its grade and its level.
	void SetLearnedSkill(const UMT2SkillDefinition* Definition, int32 InSkillLevel);
	void SetEmpty();
	// Level display, old SetSlotCountNew: in-grade level with the M/G prefix look ("M1"..).
	void SetLevel(int32 SkillLevel, bool bCurrentGrade);
	void SetPlusVisible(bool bVisible);
	void SetCover(EMT2SlotCover InCover);

	int32 GetSkillVnum() const { return SkillVnum; }
	int32 GetSkillLevel() const { return SkillLevel; }

	UPROPERTY(BlueprintAssignable, Category = "Skills")
	FMT2SkillSlotClickedSignature OnSlotClicked;

	UPROPERTY(BlueprintAssignable, Category = "Skills")
	FMT2SkillSlotClickedSignature OnPlusClicked;

	UPROPERTY(BlueprintAssignable, Category = "Skills")
	FMT2SkillSlotClickedSignature OnSlotRightClicked;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

private:
	UFUNCTION() void HandleSlotClicked();
	UFUNCTION() void HandlePlusClicked();
	UFUNCTION() void HandlePrimaryStatsChanged(FMT2PrimaryStats OldStats, FMT2PrimaryStats NewStats);
	UFUNCTION() void HandleCombatStatsChanged(FMT2CombatStats OldStats, FMT2CombatStats NewStats);

	// Display-only cells still draw the icon, level and cooldown drain and still raise the tooltip,
	// but never handle clicks or show the plus button, so a host widget keeps its own mouse
	// behavior - the quick slot bar embeds one of these and drives use/carry/clear itself. The host
	// already paints slot_base, so the cell drops its own background too.
	UPROPERTY(EditAnywhere, Category = "Skills")
	bool bDisplayOnly = false;

	UPROPERTY(EditAnywhere, Category = "Skills")
	TSubclassOf<UMT2SkillTooltipWidget> TooltipClass;

	// Tint of the icon while the skill recharges.
	UPROPERTY(EditAnywhere, Category = "Skills")
	FLinearColor CooldownTint = FLinearColor(0.45f, 0.5f, 0.7f, 1.0f);

	UPROPERTY(meta = (BindWidget)) TObjectPtr<UWidget> SlotBackground;
	// The skill set chooses its picture.
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UMT2AtlasImage> IconImage;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UMT2SlotEffectWidget> ActiveEffect;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UProgressBar> CooldownBar;
	// The frame of a usable skill, the same under the mouse, and the lid over a grade not reached.
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UWidget> CoverImage;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UWidget> HoveredCoverImage;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UWidget> ClosedCoverImage;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> SlotButton;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UTextBlock> CountText;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> PlusButton;
	UPROPERTY(Transient) TObjectPtr<UMT2SkillTooltipWidget> SkillTooltip;

	void RefreshTooltip();
	void RefreshCover();
	void BindStatSources();
	void UnbindStatSources();
	ESlateVisibility GetIconVisibility() const;

	TWeakObjectPtr<const UMT2SkillDefinition> SkillDefinition;
	TWeakObjectPtr<UMT2PrimaryStatsComponent> BoundStatePrimaryStats;
	TWeakObjectPtr<UMT2PrimaryStatsComponent> BoundCharacterPrimaryStats;
	TWeakObjectPtr<UMT2CombatStatsComponent> BoundCombatStats;
	int32 SkillVnum = 0;
	int32 SkillLevel = 0;
	int32 DisplayGrade = 0;
	EMT2SlotCover Cover = EMT2SlotCover::None;
	bool bOnCooldown = false;
	bool bActiveSkill = false;
	bool bCurrentGradeCell = false;
};
