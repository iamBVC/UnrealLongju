/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "UI/MT2SkillSlotWidget.h"

#include "Characters/MT2PlayerCharacter.h"
#include "Components/Button.h"
#include "Components/MT2StatusEffectComponent.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "InputCoreTypes.h"
#include "Player/MT2PlayerState.h"
#include "Skills/MT2SkillComponent.h"
#include "Skills/MT2SkillDefinition.h"
#include "Skills/MT2SkillTypes.h"
#include "Stats/MT2CombatStatsComponent.h"
#include "Stats/MT2PrimaryStatsComponent.h"
#include "UI/MT2AtlasImage.h"
#include "UI/MT2SkillTooltipWidget.h"
#include "UI/MT2SlotEffectWidget.h"

void UMT2SkillSlotWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SlotButton->OnClicked.AddUniqueDynamic(this, &UMT2SkillSlotWidget::HandleSlotClicked);
	PlusButton->OnClicked.AddUniqueDynamic(this, &UMT2SkillSlotWidget::HandlePlusClicked);
	SlotBackground->SetVisibility(bDisplayOnly ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	// Without the button the host's mouse handling sees the click; the icon below stays
	// hit-testable so hovering the cell still resolves this widget's tooltip.
	SlotButton->SetVisibility(bDisplayOnly ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
	SetEmpty();
}

void UMT2SkillSlotWidget::NativeConstruct()
{
	Super::NativeConstruct();
	BindStatSources();
}

void UMT2SkillSlotWidget::NativeDestruct()
{
	UnbindStatSources();
	Super::NativeDestruct();
}

ESlateVisibility UMT2SkillSlotWidget::GetIconVisibility() const
{
	return bDisplayOnly ? ESlateVisibility::Visible : ESlateVisibility::HitTestInvisible;
}

void UMT2SkillSlotWidget::SetSkill(const UMT2SkillDefinition* Definition, int32 Grade)
{
	SkillVnum = Definition ? Definition->Vnum : 0;
	SkillDefinition = Definition;
	DisplayGrade = Grade;
	RefreshTooltip();
	UTexture2D* Atlas = Definition ? Definition->IconAtlas.LoadSynchronous() : nullptr;
	const FMT2AtlasRect Region = Definition ? Definition->GetIconRegion(static_cast<EMT2SkillMastery>(Grade)) : FMT2AtlasRect(0, 0, 0, 0);
	if (Atlas && Region.IsValid())
	{
		IconImage->SetAtlas(Atlas, Region);
		IconImage->SetVisibility(GetIconVisibility());
	}
	else
	{
		IconImage->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UMT2SkillSlotWidget::SetLearnedSkill(const UMT2SkillDefinition* Definition, int32 InSkillLevel)
{
	SetSkill(Definition, FMath::Min(static_cast<int32>(MT2SkillMastery::FromLevel(InSkillLevel)), 2));
	SetLevel(InSkillLevel, true);
}

void UMT2SkillSlotWidget::SetEmpty()
{
	SkillVnum = 0;
	SkillDefinition.Reset();
	SetCover(EMT2SlotCover::None);
	SetToolTip(nullptr);
	CooldownBar->SetVisibility(ESlateVisibility::Collapsed);
	IconImage->SetVisibility(ESlateVisibility::Collapsed);
	ActiveEffect->SetEffectVisible(false);
	bActiveSkill = false;
	CountText->SetText(FText::GetEmpty());
	PlusButton->SetVisibility(ESlateVisibility::Collapsed);
}

void UMT2SkillSlotWidget::SetLevel(int32 InSkillLevel, bool bCurrentGrade)
{
	bCurrentGradeCell = bCurrentGrade;
	if (SkillLevel != InSkillLevel)
	{
		SkillLevel = InSkillLevel;
		RefreshTooltip();
	}
	if (!bCurrentGrade || SkillLevel <= 0)
	{
		CountText->SetText(FText::GetEmpty());
		return;
	}

	// Riding shows the horse's level as it is (uicharacter.py SKILL_INDEX_RIDING).
	if (SkillVnum == MT2SkillLimits::HorseRidingSkillVnum)
	{
		CountText->SetText(FText::AsNumber(SkillLevel));
		return;
	}

	// Old SetSlotCountNew: the in-grade level with the mastery prefix (17, M3, G10, P).
	const EMT2SkillMastery Mastery = MT2SkillMastery::FromLevel(SkillLevel);
	FString Display;
	switch (Mastery)
	{
	case EMT2SkillMastery::Normal: Display = FString::FromInt(SkillLevel); break;
	case EMT2SkillMastery::Master: Display = FString::Printf(TEXT("M%d"), SkillLevel - 19); break;
	case EMT2SkillMastery::GrandMaster: Display = FString::Printf(TEXT("G%d"), SkillLevel - 29); break;
	case EMT2SkillMastery::PerfectMaster: Display = TEXT("P"); break;
	}
	CountText->SetText(FText::FromString(Display));
}

void UMT2SkillSlotWidget::SetCover(EMT2SlotCover InCover)
{
	Cover = InCover;
	RefreshCover();
}

void UMT2SkillSlotWidget::RefreshCover()
{
	const auto Show = [](UWidget* Image, bool bShow) { Image->SetVisibility(bShow ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed); };
	Show(CoverImage, Cover == EMT2SlotCover::Frame && !IsHovered());
	Show(HoveredCoverImage, Cover == EMT2SlotCover::Frame && IsHovered());
	Show(ClosedCoverImage, Cover == EMT2SlotCover::Closed);
}

void UMT2SkillSlotWidget::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);
	RefreshCover();
}

void UMT2SkillSlotWidget::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);
	RefreshCover();
}

void UMT2SkillSlotWidget::SetPlusVisible(bool bVisible)
{
	PlusButton->SetVisibility(bVisible && !bDisplayOnly ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
}

void UMT2SkillSlotWidget::RefreshTooltip()
{
	const UMT2SkillDefinition* Definition = SkillDefinition.Get();
	if (!Definition)
	{
		SetToolTip(nullptr);
		return;
	}
	if (!SkillTooltip && TooltipClass)
	{
		SkillTooltip = CreateWidget<UMT2SkillTooltipWidget>(GetOwningPlayer(), TooltipClass);
	}
	if (SkillTooltip)
	{
		SkillTooltip->SetSkill(Definition, SkillLevel);
		SetToolTip(SkillTooltip);
	}
}

void UMT2SkillSlotWidget::BindStatSources()
{
	const APlayerController* Controller = GetOwningPlayer();
	AMT2PlayerState* State = Controller ? Controller->GetPlayerState<AMT2PlayerState>() : nullptr;
	AMT2PlayerCharacter* Character = Cast<AMT2PlayerCharacter>(GetOwningPlayerPawn());
	UMT2PrimaryStatsComponent* StatePrimaryStats = State ? State->GetPrimaryStatsComponent() : nullptr;
	UMT2PrimaryStatsComponent* CharacterPrimaryStats = Character ? Character->GetPrimaryStatsComponent() : nullptr;
	UMT2CombatStatsComponent* CombatStats = Character ? Character->GetCombatStatsComponent() : nullptr;

	if (BoundStatePrimaryStats.Get() == StatePrimaryStats
		&& BoundCharacterPrimaryStats.Get() == CharacterPrimaryStats
		&& BoundCombatStats.Get() == CombatStats)
	{
		return;
	}

	UnbindStatSources();
	BoundStatePrimaryStats = StatePrimaryStats;
	BoundCharacterPrimaryStats = CharacterPrimaryStats;
	BoundCombatStats = CombatStats;

	if (StatePrimaryStats)
	{
		StatePrimaryStats->OnPrimaryStatsChanged.AddUniqueDynamic(
			this, &UMT2SkillSlotWidget::HandlePrimaryStatsChanged);
	}
	if (CharacterPrimaryStats && CharacterPrimaryStats != StatePrimaryStats)
	{
		CharacterPrimaryStats->OnPrimaryStatsChanged.AddUniqueDynamic(
			this, &UMT2SkillSlotWidget::HandlePrimaryStatsChanged);
	}
	if (CombatStats)
	{
		CombatStats->OnCombatStatsChanged.AddUniqueDynamic(
			this, &UMT2SkillSlotWidget::HandleCombatStatsChanged);
	}
	RefreshTooltip();
}

void UMT2SkillSlotWidget::UnbindStatSources()
{
	if (UMT2PrimaryStatsComponent* Stats = BoundStatePrimaryStats.Get())
	{
		Stats->OnPrimaryStatsChanged.RemoveDynamic(this, &UMT2SkillSlotWidget::HandlePrimaryStatsChanged);
	}
	if (UMT2PrimaryStatsComponent* Stats = BoundCharacterPrimaryStats.Get())
	{
		Stats->OnPrimaryStatsChanged.RemoveDynamic(this, &UMT2SkillSlotWidget::HandlePrimaryStatsChanged);
	}
	if (UMT2CombatStatsComponent* Stats = BoundCombatStats.Get())
	{
		Stats->OnCombatStatsChanged.RemoveDynamic(this, &UMT2SkillSlotWidget::HandleCombatStatsChanged);
	}
	BoundStatePrimaryStats.Reset();
	BoundCharacterPrimaryStats.Reset();
	BoundCombatStats.Reset();
}

void UMT2SkillSlotWidget::HandlePrimaryStatsChanged(FMT2PrimaryStats, FMT2PrimaryStats)
{
	RefreshTooltip();
}

void UMT2SkillSlotWidget::HandleCombatStatsChanged(FMT2CombatStats, FMT2CombatStats)
{
	RefreshTooltip();
}

void UMT2SkillSlotWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	BindStatSources();

	const AMT2PlayerCharacter* Character = Cast<AMT2PlayerCharacter>(GetOwningPlayerPawn());
	const UMT2StatusEffectComponent* StatusEffects = Character
		? Character->GetStatusEffectComponent() : nullptr;
	const bool bNowActive = bCurrentGradeCell && SkillVnum > 0 && StatusEffects
		&& StatusEffects->HasEffectType(FMT2AffectIdentifier::FromSkillVnum(SkillVnum));
	if (bNowActive != bActiveSkill)
	{
		bActiveSkill = bNowActive;
		ActiveEffect->SetEffectVisible(bActiveSkill);
	}

	if (SkillVnum <= 0)
	{
		return;
	}

	const APlayerController* Controller = GetOwningPlayer();
	const AMT2PlayerState* State = Controller ? Controller->GetPlayerState<AMT2PlayerState>() : nullptr;
	const UMT2SkillComponent* Skills = State ? State->GetSkillComponent() : nullptr;
	// Quickbar cells are display-only and must always reflect the replicated value, even if their
	// delegate was bound after a fast-array update. This also swaps the atlas region at M/G/P.
	if (bDisplayOnly && Skills && SkillVnum > 0)
	{
		const int32 CurrentLevel = Skills->GetSkillLevel(SkillVnum);
		if (CurrentLevel != SkillLevel)
		{
			SetLearnedSkill(SkillDefinition.Get(), CurrentLevel);
		}
	}
	float Duration = 0.0f;
	const float Remaining = Skills ? Skills->GetCooldownRemaining(SkillVnum, Duration) : 0.0f;
	const bool bCooling = Remaining > 0.0f && Duration > 0.0f;

	if (bCooling)
	{
		CooldownBar->SetVisibility(ESlateVisibility::HitTestInvisible);
		CooldownBar->SetPercent(Remaining / Duration);
	}
	else if (CooldownBar->GetVisibility() != ESlateVisibility::Collapsed)
	{
		CooldownBar->SetVisibility(ESlateVisibility::Collapsed);
	}

	if (bCooling != bOnCooldown)
	{
		bOnCooldown = bCooling;
		IconImage->SetColorAndOpacity(bCooling ? CooldownTint : FLinearColor::White);
	}
}

FReply UMT2SkillSlotWidget::NativeOnPreviewMouseButtonDown(
	const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// The SlotButton handles left clicks; right clicks need catching here.
	// Display-only cells stay out of it entirely and let the host handle both buttons.
	if (!bDisplayOnly && SkillVnum > 0 && InMouseEvent.GetEffectingButton() == EKeys::RightMouseButton)
	{
		OnSlotRightClicked.Broadcast(SkillVnum);
		return FReply::Handled();
	}
	return Super::NativeOnPreviewMouseButtonDown(InGeometry, InMouseEvent);
}

void UMT2SkillSlotWidget::HandleSlotClicked()
{
	if (SkillVnum > 0)
	{
		OnSlotClicked.Broadcast(SkillVnum);
	}
}

void UMT2SkillSlotWidget::HandlePlusClicked()
{
	if (SkillVnum > 0)
	{
		OnPlusClicked.Broadcast(SkillVnum);
	}
}
