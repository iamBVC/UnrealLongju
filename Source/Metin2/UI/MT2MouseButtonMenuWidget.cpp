/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "UI/MT2MouseButtonMenuWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "Input/MT2MouseButtonSubsystem.h"
#include "InputCoreTypes.h"
#include "Player/MT2PlayerState.h"
#include "Skills/MT2SkillComponent.h"
#include "Skills/MT2SkillDefinition.h"
#include "Skills/MT2SkillSet.h"
#include "UI/MT2AtlasButton.h"
#include "UI/MT2SkillSlotWidget.h"
#include "UI/MT2WidgetUtils.h"

#if WITH_EDITOR
void UMT2MouseButtonMenuWidget::ValidateCompiledWidgetTree(const UWidgetTree& BlueprintWidgetTree, IWidgetCompilerLog& CompileLog) const
{
	Super::ValidateCompiledWidgetTree(BlueprintWidgetTree, CompileLog);
	MT2WidgetUtils::ValidateNumbered(BlueprintWidgetTree, UMT2SkillSlotWidget::StaticClass(), TEXT("SkillSlot"), SkillSlotCount, CompileLog);
}
#endif

void UMT2MouseButtonMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	LeftAttackButton->OnClicked.AddUniqueDynamic(this, &UMT2MouseButtonMenuWidget::HandleLeftAttack);
	LeftAutoAttackButton->OnClicked.AddUniqueDynamic(this, &UMT2MouseButtonMenuWidget::HandleLeftAutoAttack);
	LeftCameraButton->OnClicked.AddUniqueDynamic(this, &UMT2MouseButtonMenuWidget::HandleLeftCamera);
	RightAttackButton->OnClicked.AddUniqueDynamic(this, &UMT2MouseButtonMenuWidget::HandleRightAttack);
	RightCameraButton->OnClicked.AddUniqueDynamic(this, &UMT2MouseButtonMenuWidget::HandleRightCamera);
	MT2WidgetUtils::FindNumbered(*WidgetTree, TEXT("SkillSlot"), SkillSlotCount, SkillSlots);
	for (UMT2SkillSlotWidget* Cell : SkillSlots)
	{
		Cell->OnSlotClicked.AddUniqueDynamic(this, &UMT2MouseButtonMenuWidget::HandleSkillClicked);
	}
	// The designer sees everything; the game starts with both menus closed.
	LeftMenu->SetVisibility(ESlateVisibility::Collapsed);
	RightMenu->SetVisibility(ESlateVisibility::Collapsed);
	CameraHint->SetVisibility(ESlateVisibility::Collapsed);
}

void UMT2MouseButtonMenuWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	const UMT2MouseButtonSubsystem* Buttons = GetMouseButtons();
	const APlayerController* Controller = GetOwningPlayer();
	const bool bHint = Buttons && Controller && Buttons->GetFunction(EMT2MouseButton::Right) == EMT2MouseFunction::Skill &&
		Controller->IsInputKeyDown(EKeys::LeftControl);
	CameraHint->SetVisibility(bHint ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}

UMT2MouseButtonSubsystem* UMT2MouseButtonMenuWidget::GetMouseButtons() const
{
	return ULocalPlayer::GetSubsystem<UMT2MouseButtonSubsystem>(GetOwningLocalPlayer());
}

const UMT2AtlasButton* UMT2MouseButtonMenuWidget::GetEntry(EMT2MouseButton Button, EMT2MouseFunction Function) const
{
	const bool bLeft = Button == EMT2MouseButton::Left;
	switch (Function)
	{
	case EMT2MouseFunction::Attack: return bLeft ? LeftAttackButton : RightAttackButton;
	case EMT2MouseFunction::AutoAttack: return bLeft ? LeftAutoAttackButton : nullptr;
	case EMT2MouseFunction::Camera: return bLeft ? LeftCameraButton : RightCameraButton;
	default: return nullptr;
	}
}

void UMT2MouseButtonMenuWidget::ToggleMenu(EMT2MouseButton Button)
{
	UWidget* Menu = Button == EMT2MouseButton::Left ? LeftMenu : RightMenu;
	const bool bOpen = !Menu->IsVisible();
	if (bOpen && Button == EMT2MouseButton::Right) { RefreshSkills(); }
	Menu->SetVisibility(bOpen ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
}

// uitaskbar.py OpenSelectSkill: the learned skills, except those that are cast without a target.
void UMT2MouseButtonMenuWidget::RefreshSkills()
{
	const AMT2PlayerState* State = GetOwningPlayerState<AMT2PlayerState>();
	const UMT2SkillComponent* Skills = State ? State->GetSkillComponent() : nullptr;
	const UMT2SkillSet* Set = Skills ? Skills->GetSkillSet() : nullptr;
	int32 Used = 0;
	for (int32 Index = 0; Set && Index < Set->ActiveSkills.Num() && Used < SkillSlots.Num(); ++Index)
	{
		const UMT2SkillDefinition* Definition = Set->ActiveSkills[Index];
		const int32 Level = Definition ? Skills->GetSkillLevel(Definition->Vnum) : 0;
		if (Level <= 0 || Definition->SkillType != EMT2SkillType::Active || Definition->HasClientAttribute(TEXT("STANDING_SKILL")))
		{
			continue;
		}
		SkillSlots[Used]->SetLearnedSkill(Definition, Level);
		SkillSlots[Used]->SetCover(EMT2SlotCover::Frame);
		SkillSlots[Used++]->SetVisibility(ESlateVisibility::Visible);
	}
	for (; Used < SkillSlots.Num(); ++Used) { SkillSlots[Used]->SetVisibility(ESlateVisibility::Collapsed); }
}

void UMT2MouseButtonMenuWidget::Choose(EMT2MouseButton Button, EMT2MouseFunction Function)
{
	(Button == EMT2MouseButton::Left ? LeftMenu : RightMenu)->SetVisibility(ESlateVisibility::Collapsed);
	if (UMT2MouseButtonSubsystem* Buttons = GetMouseButtons()) { Buttons->SelectFunction(Button, Function); }
}

void UMT2MouseButtonMenuWidget::HandleLeftAttack() { Choose(EMT2MouseButton::Left, EMT2MouseFunction::Attack); }
void UMT2MouseButtonMenuWidget::HandleLeftAutoAttack() { Choose(EMT2MouseButton::Left, EMT2MouseFunction::AutoAttack); }
void UMT2MouseButtonMenuWidget::HandleLeftCamera() { Choose(EMT2MouseButton::Left, EMT2MouseFunction::Camera); }
void UMT2MouseButtonMenuWidget::HandleRightAttack() { Choose(EMT2MouseButton::Right, EMT2MouseFunction::Attack); }
void UMT2MouseButtonMenuWidget::HandleRightCamera() { Choose(EMT2MouseButton::Right, EMT2MouseFunction::Camera); }

void UMT2MouseButtonMenuWidget::HandleSkillClicked(int32 SkillVnum)
{
	RightMenu->SetVisibility(ESlateVisibility::Collapsed);
	if (UMT2MouseButtonSubsystem* Buttons = GetMouseButtons()) { Buttons->SelectSkill(SkillVnum); }
}
