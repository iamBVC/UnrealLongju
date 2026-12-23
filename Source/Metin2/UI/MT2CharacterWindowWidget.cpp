/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "UI/MT2CharacterWindowWidget.h"

#include "Characters/MT2CharacterAppearanceSettings.h"
#include "Characters/MT2PlayerCharacter.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "UI/MT2QuestLogWidget.h"
#include "UI/MT2EmotionPageWidget.h"
#include "UI/MT2SkillPageWidget.h"
#include "Components/Image.h"
#include "Components/MT2HealthComponent.h"
#include "Components/MT2ManaComponent.h"
#include "Components/MT2MovementSpeedComponent.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "Player/MT2PlayerState.h"
#include "Stats/MT2CombatStatsComponent.h"
#include "Stats/MT2PrimaryStatsComponent.h"
#include "UI/MT2AtlasImage.h"
#include "Stats/MT2PlayerStatFormula.h"
#include "UI/MT2TitleBarWidget.h"
#include "UI/MT2UIStyle.h"

namespace
{
	// Place of the skill, emotion and mission pages in the window.
	const FVector2D PageOrigin(0.0, 24.0);
	const FVector2D PageSize(253.0, 304.0);

	void SetNumber(UTextBlock* Text, int64 Value)
	{
		if (Text)
		{
			// The original window writes plain digits, without thousands separators.
			Text->SetText(FText::AsCultureInvariant(LexToString(Value)));
		}
	}
}

void UMT2CharacterWindowWidget::NativeConstruct()
{
	Super::NativeConstruct();
	TitleBarWidget->InitializeTitleBar(185.0f, FText::FromString(TEXT("Character")));
	TitleBarWidget->OnCloseClicked.AddUniqueDynamic(this, &UMT2CharacterWindowWidget::HandleCloseClicked);
	StatsTabButton->OnClicked.AddUniqueDynamic(this, &UMT2CharacterWindowWidget::HandleStatsClicked);
	SkillsTabButton->OnClicked.AddUniqueDynamic(this, &UMT2CharacterWindowWidget::HandleSkillsClicked);
	EmotionsTabButton->OnClicked.AddUniqueDynamic(this, &UMT2CharacterWindowWidget::HandleEmotionsClicked);
	QuestsTabButton->OnClicked.AddUniqueDynamic(this, &UMT2CharacterWindowWidget::HandleQuestsClicked);
	ConstitutionPlusButton->OnClicked.AddUniqueDynamic(this, &UMT2CharacterWindowWidget::HandleConstitutionPlusClicked);
	IntelligencePlusButton->OnClicked.AddUniqueDynamic(this, &UMT2CharacterWindowWidget::HandleIntelligencePlusClicked);
	StrengthPlusButton->OnClicked.AddUniqueDynamic(this, &UMT2CharacterWindowWidget::HandleStrengthPlusClicked);
	DexterityPlusButton->OnClicked.AddUniqueDynamic(this, &UMT2CharacterWindowWidget::HandleDexterityPlusClicked);
	BuildMinusButtons();
	// The skill page content is fully native (old-client layout); the Blueprint page canvas only
	// hosts it. Existing designer children of SkillsPage stay underneath.
	if (SkillsPage && !SkillPageWidget)
	{
		SkillPageWidget = CreateWidget<UMT2SkillPageWidget>(GetOwningPlayer(), UMT2SkillPageWidget::StaticClass());
		if (UCanvasPanelSlot* PageSlot = SkillsPage->AddChildToCanvas(SkillPageWidget))
		{
			PageSlot->SetPosition(PageOrigin);
			PageSlot->SetSize(PageSize);
		}
	}

	if (EmotionsPage && !EmotionPageWidget)
	{
		// The Blueprint page only has a placeholder heading, which would show through.
		EmotionsPage->ClearChildren();
		EmotionPageWidget = CreateWidget<UMT2EmotionPageWidget>(GetOwningPlayer(), UMT2EmotionPageWidget::StaticClass());
		if (UCanvasPanelSlot* PageSlot = EmotionsPage->AddChildToCanvas(EmotionPageWidget))
		{
			PageSlot->SetPosition(PageOrigin);
			PageSlot->SetSize(PageSize);
		}
	}

	// Same arrangement for the quest log: native content hosted by the Blueprint's page canvas.
	if (QuestsPage && !QuestLogWidget)
	{
		QuestLogWidget = CreateWidget<UMT2QuestLogWidget>(GetOwningPlayer(), UMT2QuestLogWidget::StaticClass());
		if (UCanvasPanelSlot* PageSlot = QuestsPage->AddChildToCanvas(QuestLogWidget))
		{
			PageSlot->SetPosition(PageOrigin);
			PageSlot->SetSize(PageSize);
		}
	}

	BindPlayerState();
	BindPlayerCharacter();
	SetActivePage(ActivePage);
	SetVisibility(ESlateVisibility::Collapsed);
}

void UMT2CharacterWindowWidget::NativeDestruct()
{
	UnbindPlayerCharacter();
	UnbindPlayerState();
	Super::NativeDestruct();
}

void UMT2CharacterWindowWidget::ToggleWindow(EMT2CharacterWindowPage Page)
{
	SetActivePage(Page);
	const bool bShow = GetVisibility() != ESlateVisibility::Visible;
	SetVisibility(bShow ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (bShow)
	{
		BindPlayerState();
		BindPlayerCharacter();
		RefreshStats();
	}
}

void UMT2CharacterWindowWidget::SetActivePage(EMT2CharacterWindowPage Page)
{
	ActivePage = Page;
	StatsPage->SetVisibility(Page == EMT2CharacterWindowPage::Stats ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	SkillsPage->SetVisibility(Page == EMT2CharacterWindowPage::Skills ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	EmotionsPage->SetVisibility(Page == EMT2CharacterWindowPage::Emotions ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	QuestsPage->SetVisibility(Page == EMT2CharacterWindowPage::Quests ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	StatsTabButton->SetIsEnabled(Page != EMT2CharacterWindowPage::Stats);
	SkillsTabButton->SetIsEnabled(Page != EMT2CharacterWindowPage::Skills);
	EmotionsTabButton->SetIsEnabled(Page != EMT2CharacterWindowPage::Emotions);
	QuestsTabButton->SetIsEnabled(Page != EMT2CharacterWindowPage::Quests);
	if (UMT2AtlasImage* Tabs = Cast<UMT2AtlasImage>(TabBackground))
	{
		// tab_1.sub to tab_4.sub: one picture of the four tabs for each open page.
		const int32 Index = int32(Page);
		Tabs->SetAtlasRegion(FMT2AtlasRect(253.0f * (Index % 2), 37.0f * (Index / 2), 253.0f, 37.0f));
	}
	const TCHAR* Title = Page == EMT2CharacterWindowPage::Stats ? TEXT("Character")
		: Page == EMT2CharacterWindowPage::Skills ? TEXT("Skill")
		: Page == EMT2CharacterWindowPage::Emotions ? TEXT("Emotion") : TEXT("Missions");
	// Only the status page leaves room for the portrait.
	const bool bPortrait = Page == EMT2CharacterWindowPage::Stats;
	const float TitleWidth = bPortrait ? 185.0f : 238.0f;
	if (UCanvasPanelSlot* TitleSlot = Cast<UCanvasPanelSlot>(TitleBarWidget->Slot))
	{
		TitleSlot->SetPosition(FVector2D(bPortrait ? 61.0 : 8.0, 7.0));
		TitleSlot->SetSize(FVector2D(TitleWidth, 23.0));
	}
	TitleBarWidget->InitializeTitleBar(TitleWidth, FText::FromString(Title));
	RefreshStats();
}

void UMT2CharacterWindowWidget::RefreshStats()
{
	BindPlayerState();
	BindPlayerCharacter();
	const AMT2PlayerState* State = BoundPlayerState.Get();
	if (!State)
	{
		return;
	}

	CharacterNameText->SetText(FText::FromString(State->GetCharacterName()));
	GuildNameText->SetText(FText::FromString(State->GetGuildName().IsEmpty() ? TEXT("-") : State->GetGuildName()));
	SetNumber(LevelValueText, State->GetCharacterLevel());
	SetNumber(ExperienceValueText, State->GetExperience());
	SetNumber(RequiredExperienceValueText, State->GetRequiredExperienceForNextLevel());
	SetNumber(StatPointsValueText, State->GetUnspentStatPoints());
	SetNumber(SkillPointsValueText, State->GetUnspentSkillPoints());
	const FMT2CharacterAppearanceAsset* AppearanceAsset =
		GetDefault<UMT2CharacterAppearanceSettings>()->FindAppearance(
			State->GetCharacterAppearance());
	if (UTexture2D* FaceTexture = AppearanceAsset
		? AppearanceAsset->FaceTexture.LoadSynchronous() : nullptr)
	{
		FaceImage->SetBrushFromTexture(FaceTexture, true);
	}
	else
	{
		// Do not leave the Blueprint's default warrior portrait visible when an appearance asset is
		// missing from a cook or otherwise fails to load.
		FaceImage->SetBrushFromTexture(nullptr);
	}

	FMT2PrimaryStats PrimaryStats;
	FMT2PrimaryStats BasePrimaryStats;
	if (const UMT2PrimaryStatsComponent* StateStats = State->GetPrimaryStatsComponent())
	{
		PrimaryStats = StateStats->GetCalculatedStats();
		BasePrimaryStats = StateStats->GetBaseStats();
	}
	const AMT2PlayerCharacter* Character = BoundPlayerCharacter.Get();
	if (Character && Character->GetPrimaryStatsComponent())
	{
		const FMT2PrimaryStats PawnBonuses = Character->GetPrimaryStatsComponent()->GetCalculatedStats();
		PrimaryStats.Strength += PawnBonuses.Strength;
		PrimaryStats.Dexterity += PawnBonuses.Dexterity;
		PrimaryStats.Constitution += PawnBonuses.Constitution;
		PrimaryStats.Intelligence += PawnBonuses.Intelligence;
	}
	SetNumber(ConstitutionValueText, PrimaryStats.Constitution);
	SetNumber(IntelligenceValueText, PrimaryStats.Intelligence);
	SetNumber(StrengthValueText, PrimaryStats.Strength);
	SetNumber(DexterityValueText, PrimaryStats.Dexterity);

	const bool bCanSpend = State->GetUnspentStatPoints() > 0;
	ConstitutionPlusButton->SetIsEnabled(bCanSpend && BasePrimaryStats.Constitution < 90);
	IntelligencePlusButton->SetIsEnabled(bCanSpend && BasePrimaryStats.Intelligence < 90);
	StrengthPlusButton->SetIsEnabled(bCanSpend && BasePrimaryStats.Strength < 90);
	DexterityPlusButton->SetIsEnabled(bCanSpend && BasePrimaryStats.Dexterity < 90);

	const int32 ResetCount = State->GetStatResetCount();
	const FMT2PrimaryStats Initial = MT2PlayerStatFormula::GetInitialPrimaryStats(State->GetCharacterAppearance().Race);
	const TTuple<FText, bool> Minus[] = {
		{NSLOCTEXT("MT2Character", "VitalityMinus", "Vitality Adjustment (Remaining chance: {0})"), BasePrimaryStats.Constitution > Initial.Constitution},
		{NSLOCTEXT("MT2Character", "IntelligenceMinus", "Intelligence Adjustment (Remaining chance: {0})"), BasePrimaryStats.Intelligence > Initial.Intelligence},
		{NSLOCTEXT("MT2Character", "StrengthMinus", "Strength Adjustment (Remaining chance: {0})"), BasePrimaryStats.Strength > Initial.Strength},
		{NSLOCTEXT("MT2Character", "DexterityMinus", "Dexterity Adjustment (Remaining chance: {0})"), BasePrimaryStats.Dexterity > Initial.Dexterity}};
	for (int32 Index = 0; Index < MinusButtons.Num() && Index < UE_ARRAY_COUNT(Minus); ++Index)
	{
		MinusButtons[Index]->SetVisibility(ResetCount > 0 ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		MinusButtons[Index]->SetIsEnabled(Minus[Index].Get<1>());
		MinusButtons[Index]->SetToolTipText(FText::Format(Minus[Index].Get<0>(), ResetCount));
	}

	if (!Character)
	{
		return;
	}
	const UMT2HealthComponent* Health = Character->GetHealthComponent();
	const UMT2ManaComponent* Mana = Character->GetManaComponent();
	HealthValueText->SetText(FText::FromString(FString::Printf(TEXT("%d/%d"),
		FMath::RoundToInt(Health ? Health->GetHealth() : 0.0f), FMath::RoundToInt(Health ? Health->GetMaxHealth() : 0.0f))));
	ManaValueText->SetText(FText::FromString(FString::Printf(TEXT("%d/%d"),
		FMath::RoundToInt(Mana ? Mana->GetMana() : 0.0f), FMath::RoundToInt(Mana ? Mana->GetMaxMana() : 0.0f))));

	const FMT2CombatStats CombatStats = Character->GetCombatStatsComponent()
		? Character->GetCombatStatsComponent()->GetCalculatedStats() : FMT2CombatStats();
	const int32 DamageMin = FMath::RoundToInt(CombatStats.DamageMin), DamageMax = FMath::RoundToInt(CombatStats.DamageMax);
	AttackValueText->SetText(FText::FromString(DamageMin == DamageMax
		? LexToString(DamageMin) : FString::Printf(TEXT("%d-%d"), DamageMin, DamageMax)));
	SetNumber(DefenseValueText, FMath::RoundToInt(CombatStats.Defense));
	SetNumber(AttackSpeedValueText, CombatStats.AttackSpeed);
	SetNumber(MovementSpeedValueText, FMath::RoundToInt(Character->GetMovementSpeedComponent()
		? Character->GetMovementSpeedComponent()->GetMovementSpeed() : CombatStats.MovementSpeed));
	SetNumber(MagicAttackValueText, FMath::RoundToInt(CombatStats.MagicAttack));
	SetNumber(MagicDefenseValueText, FMath::RoundToInt(CombatStats.MagicDefense));
	SetNumber(EvasionValueText, FMath::RoundToInt(CombatStats.Evasion));
	// Nothing changes the casting speed yet, so it keeps the starting value of the original.
	SetNumber(CastingSpeedValueText, 100);
}

void UMT2CharacterWindowWidget::BindPlayerState()
{
	AMT2PlayerState* State = GetOwningPlayerState<AMT2PlayerState>();
	if (BoundPlayerState.Get() == State)
	{
		return;
	}
	UnbindPlayerState();
	BoundPlayerState = State;
	if (!State)
	{
		return;
	}
	State->OnExperienceChanged.AddUniqueDynamic(this, &UMT2CharacterWindowWidget::HandleExperienceChanged);
	State->OnLevelChanged.AddUniqueDynamic(this, &UMT2CharacterWindowWidget::HandleLevelChanged);
	State->OnStatPointsChanged.AddUniqueDynamic(this, &UMT2CharacterWindowWidget::HandleProgressionPointsChanged);
	State->OnStatResetCountChanged.AddUniqueDynamic(this, &UMT2CharacterWindowWidget::HandleProgressionPointsChanged);
	State->OnSkillPointsChanged.AddUniqueDynamic(this, &UMT2CharacterWindowWidget::HandleProgressionPointsChanged);
	State->OnCharacterNameChanged.AddUniqueDynamic(this, &UMT2CharacterWindowWidget::HandleCharacterNameChanged);
	State->OnCharacterAppearanceChanged.AddUniqueDynamic(this, &UMT2CharacterWindowWidget::HandleAppearanceChanged);
	State->OnGuildChanged.AddUniqueDynamic(this, &UMT2CharacterWindowWidget::HandleGuildChanged);
	if (State->GetPrimaryStatsComponent())
	{
		State->GetPrimaryStatsComponent()->OnPrimaryStatsChanged.AddUniqueDynamic(
			this, &UMT2CharacterWindowWidget::HandlePrimaryStatsChanged);
	}
}

void UMT2CharacterWindowWidget::UnbindPlayerState()
{
	if (AMT2PlayerState* State = BoundPlayerState.Get())
	{
		State->OnExperienceChanged.RemoveDynamic(this, &UMT2CharacterWindowWidget::HandleExperienceChanged);
		State->OnLevelChanged.RemoveDynamic(this, &UMT2CharacterWindowWidget::HandleLevelChanged);
		State->OnStatPointsChanged.RemoveDynamic(this, &UMT2CharacterWindowWidget::HandleProgressionPointsChanged);
		State->OnStatResetCountChanged.RemoveDynamic(this, &UMT2CharacterWindowWidget::HandleProgressionPointsChanged);
		State->OnSkillPointsChanged.RemoveDynamic(this, &UMT2CharacterWindowWidget::HandleProgressionPointsChanged);
		State->OnCharacterNameChanged.RemoveDynamic(this, &UMT2CharacterWindowWidget::HandleCharacterNameChanged);
		State->OnCharacterAppearanceChanged.RemoveDynamic(this, &UMT2CharacterWindowWidget::HandleAppearanceChanged);
		State->OnGuildChanged.RemoveDynamic(this, &UMT2CharacterWindowWidget::HandleGuildChanged);
		if (State->GetPrimaryStatsComponent())
		{
			State->GetPrimaryStatsComponent()->OnPrimaryStatsChanged.RemoveDynamic(
				this, &UMT2CharacterWindowWidget::HandlePrimaryStatsChanged);
		}
	}
	BoundPlayerState.Reset();
}

void UMT2CharacterWindowWidget::BindPlayerCharacter()
{
	AMT2PlayerCharacter* Character = Cast<AMT2PlayerCharacter>(GetOwningPlayerPawn());
	if (BoundPlayerCharacter.Get() == Character)
	{
		return;
	}
	UnbindPlayerCharacter();
	BoundPlayerCharacter = Character;
	if (!Character)
	{
		return;
	}
	Character->GetPrimaryStatsComponent()->OnPrimaryStatsChanged.AddUniqueDynamic(this, &UMT2CharacterWindowWidget::HandlePrimaryStatsChanged);
	Character->GetCombatStatsComponent()->OnCombatStatsChanged.AddUniqueDynamic(this, &UMT2CharacterWindowWidget::HandleCombatStatsChanged);
	Character->GetHealthComponent()->OnValueChanged.AddUniqueDynamic(this, &UMT2CharacterWindowWidget::HandleResourceChanged);
	Character->GetHealthComponent()->OnMaxValueChanged.AddUniqueDynamic(this, &UMT2CharacterWindowWidget::HandleResourceChanged);
	Character->GetManaComponent()->OnValueChanged.AddUniqueDynamic(this, &UMT2CharacterWindowWidget::HandleResourceChanged);
	Character->GetManaComponent()->OnMaxValueChanged.AddUniqueDynamic(this, &UMT2CharacterWindowWidget::HandleResourceChanged);
	Character->GetMovementSpeedComponent()->OnMovementSpeedChanged.AddUniqueDynamic(this, &UMT2CharacterWindowWidget::HandleMovementSpeedChanged);
}

void UMT2CharacterWindowWidget::UnbindPlayerCharacter()
{
	if (AMT2PlayerCharacter* Character = BoundPlayerCharacter.Get())
	{
		Character->GetPrimaryStatsComponent()->OnPrimaryStatsChanged.RemoveDynamic(this, &UMT2CharacterWindowWidget::HandlePrimaryStatsChanged);
		Character->GetCombatStatsComponent()->OnCombatStatsChanged.RemoveDynamic(this, &UMT2CharacterWindowWidget::HandleCombatStatsChanged);
		Character->GetHealthComponent()->OnValueChanged.RemoveDynamic(this, &UMT2CharacterWindowWidget::HandleResourceChanged);
		Character->GetHealthComponent()->OnMaxValueChanged.RemoveDynamic(this, &UMT2CharacterWindowWidget::HandleResourceChanged);
		Character->GetManaComponent()->OnValueChanged.RemoveDynamic(this, &UMT2CharacterWindowWidget::HandleResourceChanged);
		Character->GetManaComponent()->OnMaxValueChanged.RemoveDynamic(this, &UMT2CharacterWindowWidget::HandleResourceChanged);
		Character->GetMovementSpeedComponent()->OnMovementSpeedChanged.RemoveDynamic(this, &UMT2CharacterWindowWidget::HandleMovementSpeedChanged);
	}
	BoundPlayerCharacter.Reset();
}

void UMT2CharacterWindowWidget::SpendStatPoint(EMT2PrimaryStat Stat)
{
	if (AMT2PlayerState* State = BoundPlayerState.Get())
	{
		State->ServerSpendStatPoint(Stat);
	}
}

void UMT2CharacterWindowWidget::ReduceStat(EMT2PrimaryStat Stat)
{
	if (AMT2PlayerState* State = BoundPlayerState.Get())
	{
		State->ServerReduceStat(Stat);
	}
}

void UMT2CharacterWindowWidget::BuildMinusButtons()
{
	if (!MinusButtons.IsEmpty())
	{
		return;
	}
	// Windows.dds btn_minus_{up,over,down}.sub, left of the rows the plus buttons belong to.
	UTexture2D* Windows = FMT2UIStyle::LoadTexture(UMT2PathSettings::Path(TEXT("UI_WindowsAtlas")));
	for (int32 Index = 0; Index < 4; ++Index)
	{
		UButton* Button = FMT2UIStyle::AtlasButton(*WidgetTree, Windows, FMT2AtlasRegion(443, 135, 456, 148),
			FMT2AtlasRegion(430, 135, 443, 148), FMT2AtlasRegion(417, 135, 430, 148));
		FMT2UIStyle::Place(StatsPage, Button, FVector2D(5.0, 135.0 + Index * 23.0), FVector2D(13.0, 13.0));
		MinusButtons.Add(Button);
	}
	MinusButtons[0]->OnClicked.AddUniqueDynamic(this, &UMT2CharacterWindowWidget::HandleConstitutionMinusClicked);
	MinusButtons[1]->OnClicked.AddUniqueDynamic(this, &UMT2CharacterWindowWidget::HandleIntelligenceMinusClicked);
	MinusButtons[2]->OnClicked.AddUniqueDynamic(this, &UMT2CharacterWindowWidget::HandleStrengthMinusClicked);
	MinusButtons[3]->OnClicked.AddUniqueDynamic(this, &UMT2CharacterWindowWidget::HandleDexterityMinusClicked);
}

void UMT2CharacterWindowWidget::HandleConstitutionMinusClicked() { ReduceStat(EMT2PrimaryStat::Constitution); }
void UMT2CharacterWindowWidget::HandleIntelligenceMinusClicked() { ReduceStat(EMT2PrimaryStat::Intelligence); }
void UMT2CharacterWindowWidget::HandleStrengthMinusClicked() { ReduceStat(EMT2PrimaryStat::Strength); }
void UMT2CharacterWindowWidget::HandleDexterityMinusClicked() { ReduceStat(EMT2PrimaryStat::Dexterity); }

void UMT2CharacterWindowWidget::HandleExperienceChanged(int64, int64) { RefreshStats(); }
void UMT2CharacterWindowWidget::HandleLevelChanged(int32, int32) { RefreshStats(); }
void UMT2CharacterWindowWidget::HandleProgressionPointsChanged(int32, int32) { RefreshStats(); }
void UMT2CharacterWindowWidget::HandleCharacterNameChanged(const FString&) { RefreshStats(); }
void UMT2CharacterWindowWidget::HandleAppearanceChanged(const FMT2CharacterAppearance&) { RefreshStats(); }
void UMT2CharacterWindowWidget::HandleGuildChanged(int32, const FString&) { RefreshStats(); }
void UMT2CharacterWindowWidget::HandlePrimaryStatsChanged(FMT2PrimaryStats, FMT2PrimaryStats) { RefreshStats(); }
void UMT2CharacterWindowWidget::HandleCombatStatsChanged(FMT2CombatStats, FMT2CombatStats) { RefreshStats(); }
void UMT2CharacterWindowWidget::HandleResourceChanged(float, float) { RefreshStats(); }
void UMT2CharacterWindowWidget::HandleMovementSpeedChanged(float, float) { RefreshStats(); }

void UMT2CharacterWindowWidget::HandleCloseClicked() { SetVisibility(ESlateVisibility::Collapsed); }
void UMT2CharacterWindowWidget::HandleStatsClicked() { SetActivePage(EMT2CharacterWindowPage::Stats); }
void UMT2CharacterWindowWidget::HandleSkillsClicked() { SetActivePage(EMT2CharacterWindowPage::Skills); }
void UMT2CharacterWindowWidget::HandleEmotionsClicked() { SetActivePage(EMT2CharacterWindowPage::Emotions); }
void UMT2CharacterWindowWidget::HandleQuestsClicked() { SetActivePage(EMT2CharacterWindowPage::Quests); }
void UMT2CharacterWindowWidget::HandleConstitutionPlusClicked() { SpendStatPoint(EMT2PrimaryStat::Constitution); }
void UMT2CharacterWindowWidget::HandleIntelligencePlusClicked() { SpendStatPoint(EMT2PrimaryStat::Intelligence); }
void UMT2CharacterWindowWidget::HandleStrengthPlusClicked() { SpendStatPoint(EMT2PrimaryStat::Strength); }
void UMT2CharacterWindowWidget::HandleDexterityPlusClicked() { SpendStatPoint(EMT2PrimaryStat::Dexterity); }
