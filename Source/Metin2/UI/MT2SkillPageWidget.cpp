/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "UI/MT2SkillPageWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Characters/MT2PlayerCharacter.h"
#include "Components/TextBlock.h"
#include "Engine/LocalPlayer.h"
#include "Engine/Texture2D.h"
#include "Player/MT2PlayerState.h"
#include "Skills/MT2SkillComponent.h"
#include "Skills/MT2SkillDefinition.h"
#include "Skills/MT2SkillSet.h"
#include "Skills/MT2SkillTypes.h"
#include "UI/MT2AtlasButton.h"
#include "UI/MT2CursorCarrySubsystem.h"
#include "UI/MT2SkillSlotWidget.h"
#include "UI/MT2UIStyle.h"
#include "UI/MT2WidgetUtils.h"

#if WITH_EDITOR
void UMT2SkillPageWidget::ValidateCompiledWidgetTree(const UWidgetTree& BlueprintWidgetTree, IWidgetCompilerLog& CompileLog) const
{
	Super::ValidateCompiledWidgetTree(BlueprintWidgetTree, CompileLog);
	MT2WidgetUtils::ValidateNumbered(BlueprintWidgetTree, UMT2SkillSlotWidget::StaticClass(), TEXT("ActiveSlot"), ActiveSkillRows * GradeCount, CompileLog);
	MT2WidgetUtils::ValidateNumbered(BlueprintWidgetTree, UMT2SkillSlotWidget::StaticClass(), TEXT("SupportSlot"), SupportSlotCount, CompileLog);
}
#endif

void UMT2SkillPageWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	GroupButton1->OnClicked.AddUniqueDynamic(this, &UMT2SkillPageWidget::HandleGroup1Clicked);
	GroupButton2->OnClicked.AddUniqueDynamic(this, &UMT2SkillPageWidget::HandleGroup2Clicked);
	MT2WidgetUtils::FindNumbered(*WidgetTree, TEXT("ActiveSlot"), ActiveSkillRows * GradeCount, ActiveSlots);
	MT2WidgetUtils::FindNumbered(*WidgetTree, TEXT("SupportSlot"), SupportSlotCount, SupportSlots);
	for (const auto& Slots : {ActiveSlots, SupportSlots})
	{
		for (UMT2SkillSlotWidget* Cell : Slots)
		{
			Cell->OnPlusClicked.AddUniqueDynamic(this, &UMT2SkillPageWidget::HandleSlotPlusClicked);
			Cell->OnSlotClicked.AddUniqueDynamic(this, &UMT2SkillPageWidget::HandleSlotClicked);
			Cell->OnSlotRightClicked.AddUniqueDynamic(this, &UMT2SkillPageWidget::HandleSlotRightClicked);
		}
	}
}

void UMT2SkillPageWidget::NativeConstruct()
{
	Super::NativeConstruct();
	BindSkillComponent();
	RefreshSkills();
}

void UMT2SkillPageWidget::NativeDestruct()
{
	UnbindSkillComponent();
	Super::NativeDestruct();
}

void UMT2SkillPageWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	// The page is often constructed before the PlayerState (and its skill component) replicates;
	// keep retrying until the first successful bind, then delegates drive all refreshes.
	if (!BoundSkillComponent.IsValid() && GetSkillComponent())
	{
		RefreshSkills();
	}
}

AMT2PlayerState* UMT2SkillPageWidget::GetOwningMT2PlayerState() const
{
	const APlayerController* Controller = GetOwningPlayer();
	return Controller ? Controller->GetPlayerState<AMT2PlayerState>() : nullptr;
}

UMT2SkillComponent* UMT2SkillPageWidget::GetSkillComponent() const
{
	const AMT2PlayerState* State = GetOwningMT2PlayerState();
	return State ? State->GetSkillComponent() : nullptr;
}

void UMT2SkillPageWidget::BindSkillComponent()
{
	UMT2SkillComponent* Skills = GetSkillComponent();
	AMT2PlayerState* State = GetOwningMT2PlayerState();
	if (BoundSkillComponent.Get() == Skills && BoundPlayerState.Get() == State)
	{
		return;
	}
	UnbindSkillComponent();
	BoundSkillComponent = Skills;
	BoundPlayerState = State;
	if (Skills)
	{
		Skills->OnSkillLevelsChanged.AddUniqueDynamic(this, &UMT2SkillPageWidget::HandleSkillLevelsChanged);
		Skills->OnSkillGroupChanged.AddUniqueDynamic(this, &UMT2SkillPageWidget::HandleSkillGroupChanged);
	}
	if (State)
	{
		State->OnSkillPointsChanged.AddUniqueDynamic(this, &UMT2SkillPageWidget::HandleSkillPointsChanged);
		State->OnHorseSkillPointsChanged.AddUniqueDynamic(this, &UMT2SkillPageWidget::HandleSkillPointsChanged);
	}
}

void UMT2SkillPageWidget::UnbindSkillComponent()
{
	if (UMT2SkillComponent* Skills = BoundSkillComponent.Get())
	{
		Skills->OnSkillLevelsChanged.RemoveDynamic(this, &UMT2SkillPageWidget::HandleSkillLevelsChanged);
		Skills->OnSkillGroupChanged.RemoveDynamic(this, &UMT2SkillPageWidget::HandleSkillGroupChanged);
	}
	if (AMT2PlayerState* State = BoundPlayerState.Get())
	{
		State->OnSkillPointsChanged.RemoveDynamic(this, &UMT2SkillPageWidget::HandleSkillPointsChanged);
		State->OnHorseSkillPointsChanged.RemoveDynamic(this, &UMT2SkillPageWidget::HandleSkillPointsChanged);
	}
	BoundSkillComponent.Reset();
	BoundPlayerState.Reset();
}

void UMT2SkillPageWidget::RefreshSkills()
{
	BindSkillComponent();
	UMT2SkillComponent* Skills = BoundSkillComponent.Get();
	AMT2PlayerState* State = BoundPlayerState.Get();
	if (!Skills || !State)
	{
		return;
	}

	const bool bHorsePageAvailable = Skills->IsHorseSkillPageAvailable();
	bHorsePage &= bHorsePageAvailable;
	const int32 SkillPoints = State->GetUnspentSkillPoints();
	ActivePointsText->SetText(FText::AsNumber(bHorsePage ? State->GetUnspentHorseSkillPoints() : SkillPoints));

	const EMT2SkillGroup SkillGroup = Skills->GetSkillGroup();
	const EMT2CharacterRace Race = State->GetCharacterAppearance().Race;
	const UMT2SkillSet* ActiveSet = Skills->GetSkillSet();

	// Before the level-5 choice the bar offers the two groups; afterwards it names the chosen one, or
	// offers it beside the riding page once the horse is trained enough.
	const bool bChoosingGroup = SkillGroup == EMT2SkillGroup::None;
	const bool bShowButtons = bChoosingGroup || bHorsePageAvailable;
	GroupNameText->SetVisibility(bShowButtons ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	GroupNameText->SetText(ActiveSet ? ActiveSet->GroupDisplayName : FText::GetEmpty());
	GroupButton1->SetVisibility(bShowButtons ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	GroupButton2->SetVisibility(bShowButtons ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	GroupButton1->SetHeld(bHorsePageAvailable && !bHorsePage);
	GroupButton2->SetHeld(bHorsePage);
	if (bHorsePageAvailable)
	{
		GroupButton1Text->SetText(ActiveSet ? ActiveSet->GroupDisplayName : FText::GetEmpty());
		GroupButton2Text->SetText(NSLOCTEXT("MT2SkillPage", "RidingSkills", "Riding"));
	}
	else if (bChoosingGroup)
	{
		const UMT2SkillSet* Set1 = UMT2SkillSet::FindSkillSet(Race, EMT2SkillGroup::First);
		const UMT2SkillSet* Set2 = UMT2SkillSet::FindSkillSet(Race, EMT2SkillGroup::Second);
		GroupButton1Text->SetText(Set1 ? Set1->GroupDisplayName : FText::FromString(TEXT("Group 1")));
		GroupButton2Text->SetText(Set2 ? Set2->GroupDisplayName : FText::FromString(TEXT("Group 2")));
	}

	// Active board: the set's Active-type skills fill the 8 rows. Horse skills ride in the set but have
	// their own page: one cell each, down the left column.
	TArray<UMT2SkillDefinition*> BoardSkills;
	if (ActiveSet)
	{
		for (UMT2SkillDefinition* Definition : ActiveSet->ActiveSkills)
		{
			if (!Definition || Definition->SkillType != (bHorsePage ? EMT2SkillType::Horse : EMT2SkillType::Active))
			{
				continue;
			}
			BoardSkills.Add(Definition);
			if (bHorsePage)
			{
				BoardSkills.Add(nullptr);
			}
		}
	}
	for (int32 SkillIndex = 0; SkillIndex < ActiveSkillRows; ++SkillIndex)
	{
		UMT2SkillDefinition* Definition =
			BoardSkills.IsValidIndex(SkillIndex) ? BoardSkills[SkillIndex] : nullptr;
		const int32 Level = Definition ? Skills->GetSkillLevel(Definition->Vnum) : 0;
		const EMT2SkillMastery Mastery = MT2SkillMastery::FromLevel(Level);
		const int32 CurrentGrade = FMath::Min(static_cast<int32>(Mastery), GradeCount - 1);
		for (int32 Grade = 0; Grade < GradeCount; ++Grade)
		{
			UMT2SkillSlotWidget* Cell = ActiveSlots[SkillIndex * GradeCount + Grade];
			if (!Definition || (bHorsePage && Grade > 0))
			{
				Cell->SetEmpty();
				continue;
			}
			Cell->SetSkill(Definition, bHorsePage ? CurrentGrade : Grade);
			Cell->SetLevel(Level, bHorsePage || Grade == CurrentGrade);
			Cell->SetCover(!bHorsePage && Grade != CurrentGrade ? EMT2SlotCover::Closed : EMT2SlotCover::Frame);
			Cell->SetPlusVisible(Grade == 0 && Skills->CanLearnSkillByPoint(Definition->Vnum));
		}
	}

	for (int32 Index = 0; Index < SupportSlots.Num(); ++Index)
	{
		UMT2SkillDefinition* Definition = ActiveSet && ActiveSet->SupportSkills.IsValidIndex(Index)
			? ActiveSet->SupportSkills[Index].Get() : nullptr;
		UMT2SkillSlotWidget* Cell = SupportSlots[Index];
		if (!Definition)
		{
			Cell->SetEmpty();
			continue;
		}
		Cell->SetSkill(Definition, 0);
		Cell->SetLevel(Skills->GetSkillLevel(Definition->Vnum), true);
		Cell->SetCover(Skills->GetSkillLevel(Definition->Vnum) > 0 ? EMT2SlotCover::Frame : EMT2SlotCover::None);
		Cell->SetPlusVisible(Skills->CanLearnSkillByPoint(Definition->Vnum));
	}
}

void UMT2SkillPageWidget::SelectGroup(EMT2SkillGroup Group)
{
	if (UMT2SkillComponent* Skills = GetSkillComponent())
	{
		if (Skills->GetSkillGroup() == EMT2SkillGroup::None)
		{
			Skills->ServerSelectSkillGroup(Group);
		}
	}
}

void UMT2SkillPageWidget::SelectPage(bool bInHorsePage)
{
	const UMT2SkillComponent* Skills = GetSkillComponent();
	if (Skills && Skills->IsHorseSkillPageAvailable())
	{
		bHorsePage = bInHorsePage;
		RefreshSkills();
	}
}

void UMT2SkillPageWidget::HandleBarButton(EMT2SkillGroup Group, bool bInHorsePage)
{
	const UMT2SkillComponent* Skills = GetSkillComponent();
	if (Skills && Skills->GetSkillGroup() != EMT2SkillGroup::None)
	{
		SelectPage(bInHorsePage);
	}
	else
	{
		SelectGroup(Group);
	}
}

void UMT2SkillPageWidget::HandleGroup1Clicked() { HandleBarButton(EMT2SkillGroup::First, false); }
void UMT2SkillPageWidget::HandleGroup2Clicked() { HandleBarButton(EMT2SkillGroup::Second, true); }
void UMT2SkillPageWidget::HandleSkillLevelsChanged() { RefreshSkills(); }
void UMT2SkillPageWidget::HandleSkillGroupChanged(EMT2SkillGroup) { RefreshSkills(); }
void UMT2SkillPageWidget::HandleSkillPointsChanged(int32, int32) { RefreshSkills(); }

void UMT2SkillPageWidget::HandleSlotPlusClicked(int32 SkillVnum)
{
	if (UMT2SkillComponent* Skills = GetSkillComponent())
	{
		Skills->ServerLearnSkillByPoint(SkillVnum);
	}
}

void UMT2SkillPageWidget::HandleSlotClicked(int32 SkillVnum)
{
	// Left click picks the skill up onto the cursor for taskbar placement.
	UMT2SkillComponent* Skills = GetSkillComponent();
	const UMT2SkillDefinition* Definition = Skills ? Skills->FindSkillDefinition(SkillVnum) : nullptr;
	UMT2CursorCarrySubsystem* Carry = GetOwningLocalPlayer()
		? GetOwningLocalPlayer()->GetSubsystem<UMT2CursorCarrySubsystem>() : nullptr;
	if (!Definition || !Carry || Skills->GetSkillLevel(SkillVnum) <= 0)
	{
		return;
	}
	if (Carry->IsCarrying())
	{
		Carry->CancelCarry();
		return;
	}
	UTexture2D* Atlas = Definition->IconAtlas.LoadSynchronous();
	const FMT2AtlasRect Region = Definition->GetIconRegion(EMT2SkillMastery::Normal);
	if (Atlas && Region.IsValid())
	{
		Carry->BeginCarry(EMT2CarryKind::Skill, SkillVnum, INDEX_NONE, FMT2UIStyle::AtlasBrush(
			Atlas, FMT2AtlasRegion(Region.X, Region.Y, Region.X + Region.Width, Region.Y + Region.Height)));
	}
}

void UMT2SkillPageWidget::HandleSlotRightClicked(int32 SkillVnum)
{
	// Right click uses the skill (toggle skills flip on/off).
	if (AMT2PlayerCharacter* Character = Cast<AMT2PlayerCharacter>(GetOwningPlayerPawn()))
	{
		Character->ServerUseSkill(SkillVnum);
	}
}
