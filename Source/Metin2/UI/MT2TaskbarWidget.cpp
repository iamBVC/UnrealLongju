/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "UI/MT2TaskbarWidget.h"

#include "Characters/MT2CharacterBase.h"
#include "Components/Button.h"
#include "Components/MT2HealthComponent.h"
#include "Components/MT2ManaComponent.h"
#include "Components/MT2StaminaComponent.h"
#include "Components/MT2StatusEffectComponent.h"
#include "Components/MT2StatusEffectDefinition.h"
#include "Engine/LocalPlayer.h"
#include "Input/MT2MouseButtonSubsystem.h"
#include "Player/MT2PlayerState.h"
#include "Skills/MT2SkillComponent.h"
#include "UI/MT2AtlasButton.h"
#include "UI/MT2ExperienceGaugeWidget.h"
#include "UI/MT2MouseButtonMenuWidget.h"
#include "UI/MT2QuickSlotBarWidget.h"
#include "UI/MT2ResourceGaugeWidget.h"
#include "UI/MT2SkillSlotWidget.h"
#include "UI/MT2WidgetUtils.h"

void UMT2TaskbarWidget::NativeConstruct()
{
	Super::NativeConstruct();
	QuickSlotBarWidget->OnSlotActivated.AddUniqueDynamic(this, &UMT2TaskbarWidget::HandleQuickSlotActivated);
	QuickSlotBarWidget->OnChatClicked.AddUniqueDynamic(this, &UMT2TaskbarWidget::HandleChatClicked);
	MoneyButton->OnClicked.AddUniqueDynamic(this, &UMT2TaskbarWidget::HandleMoneyClicked);
	CharacterButton->OnClicked.AddUniqueDynamic(this, &UMT2TaskbarWidget::HandleCharacterClicked);
	InventoryButton->OnClicked.AddUniqueDynamic(this, &UMT2TaskbarWidget::HandleInventoryClicked);
	MessengerButton->OnClicked.AddUniqueDynamic(this, &UMT2TaskbarWidget::HandleMessengerClicked);
	SystemButton->OnClicked.AddUniqueDynamic(this, &UMT2TaskbarWidget::HandleSystemClicked);
	LeftMouseButton->OnClicked.AddUniqueDynamic(this, &UMT2TaskbarWidget::HandleLeftMouseClicked);
	RightMouseButton->OnClicked.AddUniqueDynamic(this, &UMT2TaskbarWidget::HandleRightMouseClicked);
	CurrentSkillSlot->OnSlotClicked.AddUniqueDynamic(this, &UMT2TaskbarWidget::HandleCurrentSkillClicked);
	if (!MouseButtonMenu)
	{
		MouseButtonMenu = MT2WidgetUtils::CreateFromBlueprint<UMT2MouseButtonMenuWidget>(GetOwningPlayer(), TEXT("UI_MT2MouseButtonMenu"));
	}
	if (MouseButtonMenu)
	{
		constexpr int32 AboveChat = 160;
		MouseButtonMenu->AddToViewport(AboveChat);
	}
	if (UMT2MouseButtonSubsystem* Buttons = GetMouseButtons())
	{
		Buttons->OnChanged.AddUObject(this, &UMT2TaskbarWidget::RefreshMouseButtons);
		// A new bar means another map or character, which does not keep the chosen skill.
		Buttons->RestoreSaved();
	}
	BindPlayerState();
	RefreshResourceBars();
	RefreshExperienceBar();
}

void UMT2TaskbarWidget::NativeDestruct()
{
	UnbindPlayerState();
	if (UMT2MouseButtonSubsystem* Buttons = GetMouseButtons()) { Buttons->OnChanged.RemoveAll(this); }
	if (MouseButtonMenu) { MouseButtonMenu->RemoveFromParent(); }
	Super::NativeDestruct();
}

void UMT2TaskbarWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	BindPlayerState();
	RefreshResourceBars();
	RefreshCurrentSkill();
}

void UMT2TaskbarWidget::ActivateQuickSlot(int32 SlotIndex)
{
	QuickSlotBarWidget->ActivateSlot(SlotIndex);
}

UMT2MouseButtonSubsystem* UMT2TaskbarWidget::GetMouseButtons() const
{
	return ULocalPlayer::GetSubsystem<UMT2MouseButtonSubsystem>(GetOwningLocalPlayer());
}

void UMT2TaskbarWidget::RefreshMouseButtons()
{
	const UMT2MouseButtonSubsystem* Buttons = GetMouseButtons();
	if (!Buttons || !MouseButtonMenu) { return; }
	for (const EMT2MouseButton Button : {EMT2MouseButton::Left, EMT2MouseButton::Right})
	{
		UMT2AtlasButton* Shown = Button == EMT2MouseButton::Left ? LeftMouseButton : RightMouseButton;
		if (const UMT2AtlasButton* Entry = MouseButtonMenu->GetEntry(Button, Buttons->GetFunction(Button)))
		{
			Shown->SetAtlasRegions(Entry->AtlasTexture, Entry->NormalRegion, Entry->HoveredRegion, Entry->PressedRegion);
			Shown->SetToolTipText(Entry->GetToolTipText());
		}
	}
	const bool bSkill = Buttons->GetFunction(EMT2MouseButton::Right) == EMT2MouseFunction::Skill;
	RightMouseButton->SetVisibility(bSkill ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
	CurrentSkillSlot->SetVisibility(bSkill ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	RefreshCurrentSkill();
}

void UMT2TaskbarWidget::RefreshCurrentSkill()
{
	UMT2MouseButtonSubsystem* Buttons = GetMouseButtons();
	const AMT2PlayerState* State = BoundPlayerState.Get();
	const UMT2SkillComponent* Skills = State ? State->GetSkillComponent() : nullptr;
	if (!Buttons || !Skills || Buttons->GetFunction(EMT2MouseButton::Right) != EMT2MouseFunction::Skill) { return; }
	const int32 Vnum = Buttons->GetSkillVnum();
	const int32 Level = Skills->GetSkillLevel(Vnum);
	if (Level <= 0)
	{
		// Forgotten in the meantime.
		Buttons->RestoreSaved();
	}
	else if (CurrentSkillSlot->GetSkillVnum() != Vnum || CurrentSkillSlot->GetSkillLevel() != Level)
	{
		CurrentSkillSlot->SetLearnedSkill(Skills->FindSkillDefinition(Vnum), Level);
		CurrentSkillSlot->SetCover(EMT2SlotCover::Frame);
	}
}

void UMT2TaskbarWidget::RefreshResourceBars()
{
	const AMT2CharacterBase* Character = GetOwningPlayerPawn<AMT2CharacterBase>();
	const UMT2HealthComponent* Health = Character ? Character->GetHealthComponent() : nullptr;
	const UMT2ManaComponent* Mana = Character ? Character->GetManaComponent() : nullptr;
	const UMT2StaminaComponent* Stamina = Character ? Character->GetStaminaComponent() : nullptr;
	// Pending potion recovery still to be applied, so the gauge can draw the translucent target bar.
	const UMT2StatusEffectComponent* StatusEffects = Character ? Character->GetStatusEffectComponent() : nullptr;
	const float HealthPool = StatusEffects ? StatusEffects->GetEffectValueByType(FMT2AffectIdentifier::FromBuiltin(EMT2BuiltinAffect::HealthRecovery)) : 0.0f;
	const float ManaPool = StatusEffects ? StatusEffects->GetEffectValueByType(FMT2AffectIdentifier::FromBuiltin(EMT2BuiltinAffect::ManaRecovery)) : 0.0f;
	ResourceGaugeWidget->SetResourceValues(
		Health ? Health->GetHealth() : 0.0f,
		Health ? Health->GetMaxHealth() : 0.0f,
		Mana ? Mana->GetMana() : 0.0f,
		Mana ? Mana->GetMaxMana() : 0.0f,
		Stamina ? Stamina->GetStamina() : 0.0f,
		Stamina ? Stamina->GetMaxStamina() : 0.0f,
		HealthPool, ManaPool);
}

void UMT2TaskbarWidget::BindPlayerState()
{
	AMT2PlayerState* State = GetOwningPlayerState<AMT2PlayerState>();
	if (BoundPlayerState.Get() == State)
	{
		return;
	}
	UnbindPlayerState();
	BoundPlayerState = State;
	if (State)
	{
		State->OnExperienceChanged.AddUniqueDynamic(this, &UMT2TaskbarWidget::HandleExperienceChanged);
		State->OnLevelChanged.AddUniqueDynamic(this, &UMT2TaskbarWidget::HandleLevelChanged);
		RefreshExperienceBar();
	}
}

void UMT2TaskbarWidget::UnbindPlayerState()
{
	if (AMT2PlayerState* State = BoundPlayerState.Get())
	{
		State->OnExperienceChanged.RemoveDynamic(this, &UMT2TaskbarWidget::HandleExperienceChanged);
		State->OnLevelChanged.RemoveDynamic(this, &UMT2TaskbarWidget::HandleLevelChanged);
	}
	BoundPlayerState.Reset();
}

void UMT2TaskbarWidget::RefreshExperienceBar()
{
	const AMT2PlayerState* State = BoundPlayerState.Get();
	ExperienceGaugeWidget->SetExperience(
		State ? State->GetExperience() : 0,
		State ? State->GetRequiredExperienceForNextLevel() : 0);
}

void UMT2TaskbarWidget::HandleExperienceChanged(int64 OldExperience, int64 NewExperience) { RefreshExperienceBar(); }
void UMT2TaskbarWidget::HandleLevelChanged(int32 OldLevel, int32 NewLevel) { RefreshExperienceBar(); }

void UMT2TaskbarWidget::HandleLeftMouseClicked() { if (MouseButtonMenu) { MouseButtonMenu->ToggleMenu(EMT2MouseButton::Left); } }
void UMT2TaskbarWidget::HandleRightMouseClicked() { if (MouseButtonMenu) { MouseButtonMenu->ToggleMenu(EMT2MouseButton::Right); } }
void UMT2TaskbarWidget::HandleCurrentSkillClicked(int32) { HandleRightMouseClicked(); }
void UMT2TaskbarWidget::HandleInventoryClicked() { OnInventoryClicked.Broadcast(); }
void UMT2TaskbarWidget::HandleCharacterClicked() { OnCharacterClicked.Broadcast(); }
void UMT2TaskbarWidget::HandleMessengerClicked() { OnMessengerClicked.Broadcast(); }
void UMT2TaskbarWidget::HandleSystemClicked() { OnSystemClicked.Broadcast(); }
void UMT2TaskbarWidget::HandleChatClicked() { OnChatClicked.Broadcast(); }
void UMT2TaskbarWidget::HandleMoneyClicked() { OnMoneyClicked.Broadcast(); }
void UMT2TaskbarWidget::HandleQuickSlotActivated(int32 SlotIndex) { OnQuickSlotActivated.Broadcast(SlotIndex); }
