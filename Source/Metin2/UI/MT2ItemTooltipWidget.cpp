/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "UI/MT2ItemTooltipWidget.h"
#include "Items/DragonSoul/MT2DragonSoulTypes.h"

#include "Characters/MT2PlayerCharacter.h"
#include "Components/VerticalBox.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "Items/MT2AccessorySocketRules.h"
#include "Items/MT2InventoryComponent.h"
#include "Items/MT2ItemBonusSettings.h"
#include "Items/MT2ItemBonusUtils.h"
#include "Items/MT2ItemTemplate.h"
#include "Items/MT2ItemUtils.h"
#include "Items/Templates/MT2ItemArmorTemplate.h"
#include "Items/Templates/MT2ItemAutoRecoveryTemplate.h"
#include "Items/Templates/MT2ItemBeltTemplate.h"
#include "Items/Templates/MT2ItemBlendTemplate.h"
#include "Items/Templates/MT2ItemDragonSoulTemplate.h"
#include "Items/Templates/MT2ItemEquipmentTemplate.h"
#include "Items/Templates/MT2ItemMetinStoneTemplate.h"
#include "Items/Templates/MT2ItemRecoveryTemplate.h"
#include "Items/Templates/MT2ItemRingTemplate.h"
#include "Items/Templates/MT2ItemSkillBookTemplate.h"
#include "Items/Templates/MT2ItemUniqueSpecialRideTemplate.h"
#include "Items/Templates/MT2ItemUseAbilityUpTemplate.h"
#include "Items/Templates/MT2ItemUseAffectTemplate.h"
#include "Items/Templates/MT2ItemUsePotionContinueTemplate.h"
#include "Items/Templates/MT2ItemUsePotionNoDelayTemplate.h"
#include "Items/Templates/MT2ItemUseTalismanTemplate.h"
#include "Items/Templates/MT2ItemUseTemplate.h"
#include "Items/Templates/MT2ItemUseTimeChargePercentTemplate.h"
#include "Items/Templates/MT2ItemWeaponTemplate.h"
#include "Items/Use/MT2MountItemTemplate.h"
#include "Player/MT2PlayerState.h"
#include "Quests/MT2QuestTableAsset.h"
#include "Skills/MT2SkillComponent.h"
#include "Skills/MT2SkillDefinition.h"
#include "Skills/MT2SkillSet.h"
#include "UI/MT2TooltipSocketWidget.h"
#include "UI/MT2UIStyle.h"
#include "World/MT2MapPresentationActor.h"

FString UMT2ItemTooltipWidget::DescribeAccessoryMaterial(const UMT2ItemTemplate* Template)
{
	const auto* Use = Cast<UMT2ItemUseTemplate>(Template);
	if (Use && Use->UseSubType == EMT2UseSubType::AddAccessorySocket)
	{ return TEXT("Opens a socket in an accessory.\nSuccess chance: 50%."); }
	if (Use && Use->UseSubType == EMT2UseSubType::PutIntoBeltSocket)
	{ return TEXT("Fills a belt socket.\nEnhances the belt's bonuses."); }
	if (Template && Template->Vnum == 50622) { return TEXT("This mineral has no compatible accessory."); }
	if (!Use || Use->UseSubType != EMT2UseSubType::PutIntoAccessorySocket) { return {}; }
	if (Template->Vnum < 50623 || Template->Vnum > 50638) { return TEXT("This mineral has no compatible accessory."); }
	return TEXT("Fills a socket in matching jewelry.\nEnhances the accessory's bonuses.");
}

FString UMT2ItemTooltipWidget::AccessoryBonusLines(const UMT2ItemTemplate* Template, int32 FromGrade, int32 ToGrade)
{
	if (!MT2AccessorySockets::IsAccessory(Template) || FromGrade < 0 || ToGrade > 3 || ToGrade <= FromGrade) { return {}; }
	TArray<FString> Lines;
	for (const auto& Apply : Template->Applies)
	{
		const int32 Type = static_cast<int32>(Apply.Type);
		if (Type == 0 || Type == 51) { continue; }
		const int32 Delta = MT2AccessorySockets::Bonus(Apply.Value,ToGrade) - MT2AccessorySockets::Bonus(Apply.Value,FromGrade);
		if (Delta) { Lines.Add(FormatApply(Type,Delta)); }
	}
	return FString::Join(Lines,TEXT("\n"));
}

namespace
{
	bool IsIntrinsicDamageBonus(
		const UMT2ItemTemplate* Template, const FMT2ItemBonus& Bonus,
		const UMT2ItemBonusSettings* Settings)
	{
		const UMT2ItemEquipmentTemplate* Equipment =
			Cast<UMT2ItemEquipmentTemplate>(Template);
		return Equipment && Settings &&
			Equipment->BonusAddonType == Settings->DamageAddonType &&
			(Bonus.Type == Settings->DamageAddonFormula.SkillDamageApplyType ||
			 Bonus.Type == Settings->DamageAddonFormula.AverageDamageApplyType);
	}

	bool IsMaximumBonus(
		const UMT2ItemTemplate* Template, const FMT2ItemBonus& Bonus,
		const UMT2ItemBonusSettings* Settings)
	{
		const EMT2ItemBonusTarget Target = MT2ItemBonusUtils::ResolveTarget(Template);
		const FMT2ItemBonusDefinition* Definition = Settings
			? Settings->FindDefinition(Bonus.GetTypeId(), Bonus.Kind) : nullptr;
		const int32* MaximumLevel = Definition
			? Definition->MaxLevelByItemType.Find(Target) : nullptr;
		if (!MaximumLevel)
		{
			return false;
		}
		const int32 MaxLevel = FMath::Clamp(
			*MaximumLevel, 0, Definition->Values.Num());
		return MaxLevel > 0 && Bonus.Value == Definition->Values[MaxLevel - 1];
	}

	const UMT2SkillDefinition* ResolveBookSkill(int32 SkillVnum, const AMT2PlayerState* Viewer)
	{
		if (SkillVnum <= 0)
		{
			return nullptr;
		}
		if (const UMT2SkillComponent* Skills = Viewer ? Viewer->GetSkillComponent() : nullptr)
		{
			if (const UMT2SkillDefinition* Definition = Skills->FindSkillDefinition(SkillVnum))
			{
				return Definition;
			}
		}
		return UMT2SkillSet::FindSkillAcrossSets(SkillVnum);
	}
}

UMT2ItemTooltipWidget* UMT2ItemTooltipWidget::Create(
	APlayerController* Owner, const UMT2ItemTemplate* Template, int32 Count,
	const AMT2PlayerState* Viewer, int64 ShopPrice, const TArray<FMT2ItemBonus>* Bonuses,
	const TArray<FMT2MetinSocket>* MetinSockets, int32 SkillVnum,
	int32 AutoRecoveryRemainingAmount, const FMT2AccessorySocketState* AccessorySockets, const FMT2ItemInstanceData* InstanceData, int32 ExactVnum)
{
	if (!Owner || !Template)
	{
		return nullptr;
	}
	const TSubclassOf<UMT2ItemTooltipWidget> TooltipClass = Template->ResolveTooltipClass();
	UMT2ItemTooltipWidget* Tooltip = TooltipClass ? CreateWidget<UMT2ItemTooltipWidget>(Owner, TooltipClass) : nullptr;
	if (Tooltip)
	{
		Tooltip->BuildTooltip(
			Template, Count, Viewer, ShopPrice, Bonuses, MetinSockets, SkillVnum,
			AutoRecoveryRemainingAmount, AccessorySockets, InstanceData, ExactVnum);
	}
	return Tooltip;
}

void UMT2ItemTooltipWidget::AddTypeSpecific(const UMT2ItemTemplate* Template)
{
	if (const auto* Use = Cast<UMT2ItemUseTemplate>(Template))
	{
		AddConsumable(Use);
		return;
	}
	if (const auto* Weapon = Cast<UMT2ItemWeaponTemplate>(Template))
	{
		AddSpace();
		const int32 PhysMin = Weapon->GetPhysicalDamageMin();
		const int32 PhysMax = Weapon->GetPhysicalDamageMax();
		if (PhysMax > 0)
		{
			AddLine(PhysMax > PhysMin
				? FString::Printf(TEXT("Attack Power: %d - %d"), PhysMin, PhysMax)
				: FString::Printf(TEXT("Attack Power: %d"), PhysMin), PositiveColor);
		}
		const int32 MagicMin = Weapon->GetMagicDamageMin();
		const int32 MagicMax = Weapon->GetMagicDamageMax();
		if (MagicMax > 0)
		{
			AddLine(MagicMax > MagicMin
				? FString::Printf(TEXT("Magic Attack: %d - %d"), MagicMin, MagicMax)
				: FString::Printf(TEXT("Magic Attack: %d"), MagicMin), PositiveColor);
		}
	}
	else if (const auto* Armor = Cast<UMT2ItemArmorTemplate>(Template))
	{
		if (Armor->Defense > 0)
		{
			AddSpace();
			AddLine(FString::Printf(TEXT("Defence: %d"), Armor->Defense + Armor->RefinementDefense * 2), PositiveColor);
		}
	}
	else if (Template->IsA<UMT2ItemRingTemplate>() || Template->IsA<UMT2ItemBeltTemplate>()) { AddSpace(); }
	else { return; }
	AddApplies(Template);
}

void UMT2ItemTooltipWidget::AddConsumable(const UMT2ItemUseTemplate* Use)
{
	const auto* Recovery = Cast<UMT2ItemRecoveryTemplate>(Use);
	switch (Use->UseSubType)
	{
	case EMT2UseSubType::PotionContinue:
		if (!Recovery) break;
		if (Recovery->HealthRecovery > 0) AddLine(FString::Printf(TEXT("Recovers %d HP per second"), Recovery->HealthRecovery), PositiveColor);
		else if (Recovery->ManaRecovery > 0) AddLine(FString::Printf(TEXT("Recovers %d MP per second"), Recovery->ManaRecovery), PositiveColor);
		if (const auto* ContinuedPotion = Cast<UMT2ItemUsePotionContinueTemplate>(Use))
			if (ContinuedPotion->RecoveryDurationSeconds > 0)
				AddLine(FString::Printf(TEXT("Duration: %d sec"), ContinuedPotion->RecoveryDurationSeconds), NormalColor);
		break;
	case EMT2UseSubType::Potion:  // USE_POTION: over-time restore
	case EMT2UseSubType::PotionNoDelay: // USE_POTION_NODELAY: instant restore
		if (!Recovery) break;
		if (Recovery->HealthRecovery > 0) AddLine(FString::Printf(TEXT("Restores %d HP"), Recovery->HealthRecovery), PositiveColor);
		if (Recovery->ManaRecovery > 0) AddLine(FString::Printf(TEXT("Restores %d MP"), Recovery->ManaRecovery), PositiveColor);
		if (const auto* InstantPotion = Cast<UMT2ItemUsePotionNoDelayTemplate>(Use))
		{
			if (InstantPotion->HealthRecoveryPercent > 0) AddLine(FString::Printf(TEXT("Restores %d%% of Max HP"), InstantPotion->HealthRecoveryPercent), PositiveColor);
			if (InstantPotion->ManaRecoveryPercent > 0) AddLine(FString::Printf(TEXT("Restores %d%% of Max MP"), InstantPotion->ManaRecoveryPercent), PositiveColor);
		}
		break;

	case EMT2UseSubType::AbilityUp: // USE_ABILITY_UP: timed stat buff (VALUE0=apply, VALUE1=duration s, VALUE2=magnitude)
	case EMT2UseSubType::Affect:
	{
		const auto* Ability = Cast<UMT2ItemUseAbilityUpTemplate>(Use);
		const auto* Affect = Cast<UMT2ItemUseAffectTemplate>(Use);
		if (!Ability && !Affect) break;
		const auto Bonus = Ability ? Ability->BonusType : Affect->BonusType;
		const int32 Amount = Ability ? Ability->BonusAmount : Affect->BonusAmount;
		AddLine(FormatApply(static_cast<int32>(Bonus), Amount), PositiveColor);
		const int32 Duration = Ability ? Ability->DurationSeconds : Affect->DurationSeconds;
		if (Duration > 0)
		{
			const int32 Minutes = Duration / 60;
			const int32 Seconds = Duration % 60;
			const FString DurationText = (Minutes > 0 && Seconds > 0)
				? FString::Printf(TEXT("Duration: %dm %ds"), Minutes, Seconds)
				: (Minutes > 0 ? FString::Printf(TEXT("Duration: %d min"), Minutes)
							   : FString::Printf(TEXT("Duration: %d sec"), Seconds));
			AddLine(DurationText, NormalColor);
		}
		break;
	}

	default:
		AddApplies(Use);
		break;
	}
}

FString UMT2ItemTooltipWidget::FormatApply(int32 ApplyType, int32 Value)
{
	return GetDefault<UMT2ItemBonusSettings>()->FormatBonus(ApplyType, Value);
}

void UMT2ItemTooltipWidget::AddLimits(const UMT2ItemTemplate* Template, const AMT2PlayerState* Viewer)
{
	for (const FMT2ItemLimit& Limit : Template->Limits)
	{
		if (Limit.Value <= 0)
		{
			continue;
		}
		// ELimitTypes: 1 = level (the only one the old client shows).
		if (Limit.Type == EMT2ItemLimitType::Level)
		{
			const int32 PlayerLevel = Viewer ? Viewer->GetCharacterLevel() : 0;
			AddLine(FString::Printf(TEXT("Required Level: %d"), Limit.Value),
				PlayerLevel >= Limit.Value ? NormalColor : NegativeColor);
		}
	}
}

void UMT2ItemTooltipWidget::AddLifetime(const UMT2ItemTemplate* Template, const FMT2ItemInstanceData* InstanceData)
{
	const auto Format = [](int64 Seconds)
	{
		const int64 Minutes = (FMath::Max<int64>(Seconds, 0) + 59) / 60;
		const int64 Days = Minutes / 1440, Hours = Minutes / 60 % 24;
		return Days > 0 ? FString::Printf(TEXT("%lldd %lldh"), Days, Hours)
			: Hours > 0 ? FString::Printf(TEXT("%lldh %lldm"), Hours, Minutes % 60)
			: FString::Printf(TEXT("%lldm"), Minutes);
	};
	if (const int32 WearDuration = MT2ItemUtils::GetWearDuration(Template); WearDuration > 0)
	{
		const double Remaining = InstanceData && InstanceData->RemainingWearSeconds > 0.0 ? InstanceData->RemainingWearSeconds : WearDuration;
		AddLine(FString::Printf(TEXT("Time left while worn: %s"), *Format(FMath::CeilToInt64(Remaining))), NormalColor);
	}
	if (InstanceData && InstanceData->RealtimeExpiresAt > 0)
	{
		AddLine(FString::Printf(TEXT("Expires in: %s"),
			*Format(InstanceData->RealtimeExpiresAt - FDateTime::UtcNow().ToUnixTimestamp())), NormalColor);
	}
}

void UMT2ItemTooltipWidget::AddDragonSoul(int32 Vnum, const FMT2ItemInstanceData* InstanceData)
{
	static const TCHAR* Steps[] = {TEXT("matt"), TEXT("clear"), TEXT("flawless"), TEXT("brilliant"), TEXT("excellent")};
	const FMT2DragonSoulKey Key = FMT2DragonSoulKey::FromVnum(Vnum);
	if (!Key.IsValid()) { return; }
	AddLine(FString::Printf(TEXT("Clarity: %s, Level: +%d"), Steps[Key.Step], Key.Strength), NormalColor);
	// A stone that nobody has picked up yet has no attributes and no running time.
	if (!InstanceData || InstanceData->GetBonuses().IsEmpty()) { return; }
	const int32 Seconds = FMath::CeilToInt32(InstanceData->RemainingWearSeconds);
	if (Seconds > 0)
	{
		AddLine(FString::Printf(TEXT("Time left while active: %dh %dm"), Seconds / 3600, (Seconds % 3600 + 59) / 60), NormalColor);
	}
	else { AddLine(TEXT("Expired Dragon Stone"), NegativeColor); }
}

void UMT2ItemTooltipWidget::AddApplies(const UMT2ItemTemplate* Template)
{
	for (const FMT2ItemApply& Apply : Template->Applies)
	{
		if (Apply.Type == EMT2ItemBonusType::None || Apply.Value == 0)
		{
			continue;
		}
		AddLine(FormatApply(static_cast<int32>(Apply.Type), Apply.Value),
			Apply.Value > 0 ? PositiveColor : NegativeColor);
	}
}

void UMT2ItemTooltipWidget::AddWearableRaces(const UMT2ItemTemplate* Template)
{
	if (!Cast<UMT2ItemEquipmentTemplate>(Template))
	{
		return;
	}

	struct FWearableRace
	{
		const TCHAR* Name;
		int32 AntiFlag;
	};
	static constexpr FWearableRace Races[] = {
		{ TEXT("Warrior"), 1 << 2 },
		{ TEXT("Ninja"), 1 << 3 },
		{ TEXT("Sura"), 1 << 4 },
		{ TEXT("Shaman"), 1 << 5 }
	};

	TArray<FString> AllowedRaces;
	for (const FWearableRace& Race : Races)
	{
		if ((Template->AntiFlags & Race.AntiFlag) == 0)
		{
			AllowedRaces.Add(Race.Name);
		}
	}
	if (!AllowedRaces.IsEmpty())
	{
		AddSpace();
		AddLine(FString::Join(AllowedRaces, TEXT(" ")), RaceColor);
	}
}

void UMT2ItemTooltipWidget::AddMetinSockets(
	const TArray<FMT2MetinSocket>* MetinSockets)
{
	if (!MetinSockets || MetinSockets->IsEmpty())
	{
		return;
	}

	bool bAddedSection = false;
	for (const FMT2MetinSocket& Socket : *MetinSockets)
	{
		const UMT2ItemMetinStoneTemplate* Stone = Socket.Stone.GetDefaultObject();
		if (!Stone)
		{
			continue;
		}

		if (!bAddedSection)
		{
			AddSpace();
			bAddedSection = true;
		}
		AddSocketRow(Socket.Type,Stone,FString());
	}
}

void UMT2ItemTooltipWidget::AddAccessorySockets(const UMT2ItemTemplate* Template, const FMT2AccessorySocketState& InState)
{
	const auto State = MT2AccessorySockets::Normalize(InState);
	if (!State.MaximumGrade) { return; }
	const auto* Armor = Cast<UMT2ItemArmorTemplate>(Template);
	// The client uses the same socket row for jewelry minerals and the belt's dark stone.
	const int32 MaterialVnum = Armor ? MT2AccessorySockets::RequiredMineral(Template->Vnum,Armor->ArmorSubType) : 18900;
	const auto* Material = MT2ItemUtils::ResolveTemplate(this,MaterialVnum);
	AddSpace();
	for (int32 Grade = 1; Grade <= State.MaximumGrade; ++Grade)
	{
		const bool bFilled = Grade <= State.CurrentGrade;
		AddSocketRow(EMT2MetinSocketType::Silver,bFilled ? Material : nullptr,
			bFilled ? AccessoryBonusLines(Template,Grade-1,Grade) : FString(),
			bFilled && Grade == State.CurrentGrade ? State.RemainingSeconds : 0,bFilled);
	}
}

void UMT2ItemTooltipWidget::AddSocketRow(EMT2MetinSocketType Type, const UMT2ItemTemplate* Material,
	const FString& Bonuses, int32 RemainingSeconds, bool bFilled)
{
	UMT2TooltipSocketWidget* Row = SocketClass ? CreateWidget<UMT2TooltipSocketWidget>(GetOwningPlayer(), SocketClass) : nullptr;
	if (!Row) { return; }
	TArray<FString> Gains, Penalties;
	if (const auto* Stone = Cast<UMT2ItemMetinStoneTemplate>(Material))
	{
		for (const auto& Apply : Stone->Applies)
		{
			if (Apply.Type != EMT2ItemBonusType::None && Apply.Value != 0)
			{ (Apply.Value > 0 ? Gains : Penalties).Add(FormatApply(static_cast<int32>(Apply.Type), Apply.Value)); }
		}
	}
	else if (!Bonuses.IsEmpty()) { Gains.Add(Bonuses); }
	Row->SetSocket(Type == EMT2MetinSocketType::Gold, bFilled && Material ? Material->Icon.LoadSynchronous() : nullptr,
		Material ? MT2ItemUtils::GetDisplayName(Material, Material->Vnum).ToString() : bFilled ? TEXT("Filled socket") : TEXT("Empty socket"),
		FString::Join(Gains, TEXT("\n")), FString::Join(Penalties, TEXT("\n")),
		RemainingSeconds > 0 ? FString::Printf(TEXT("Remaining: %dh %dm %ds"), RemainingSeconds / 3600, RemainingSeconds / 60 % 60, RemainingSeconds % 60) : FString());
	LinesBox->AddChildToVerticalBox(Row);
}

void UMT2ItemTooltipWidget::BuildTooltip(
	const UMT2ItemTemplate* Template, int32 Count, const AMT2PlayerState* Viewer, int64 ShopPrice,
	const TArray<FMT2ItemBonus>* Bonuses, const TArray<FMT2MetinSocket>* MetinSockets,
	int32 SkillVnum, int32 AutoRecoveryRemainingAmount, const FMT2AccessorySocketState* AccessorySockets, const FMT2ItemInstanceData* InstanceData, int32 ExactVnum)
{
	if (!Template)
	{
		return;
	}
	LinesBox->ClearChildren();

	// Name (with stack count), description, then the type-specific body.
	FString Name = Template->DisplayName.IsEmpty() ? Template->InternalName : Template->DisplayName.ToString();
	if (const UMT2ItemSkillBookTemplate* Book = Cast<UMT2ItemSkillBookTemplate>(Template))
	{
		const int32 EffectiveSkillVnum = SkillVnum > 0 ? SkillVnum : Book->GetSkillVnum();
		if (const UMT2SkillDefinition* Skill = ResolveBookSkill(EffectiveSkillVnum, Viewer))
		{
			Name = FString::Printf(TEXT("%s Skill Book"), *Skill->GetGradeDisplayName(EMT2SkillMastery::Normal).ToString());
		}
	}
	if (Count > 1)
	{
		Name += FString::Printf(TEXT(" (%d)"), Count);
	}
	AddLine(Name, Bonuses && !Bonuses->IsEmpty() ? BonusTitleColor : TitleColor);

	const bool bEquippable = Cast<UMT2ItemEquipmentTemplate>(Template) != nullptr;
	if (bEquippable && !Template->IsA<UMT2ItemDragonSoulTemplate>())
	{
		const FMT2ItemLimit* LevelLimit = Template->Limits.FindByPredicate(
			[](const FMT2ItemLimit& Limit)
			{
				return Limit.Type == EMT2ItemLimitType::Level;
			});
		AddLine(FString::Printf(TEXT("From Level: %d"),
			LevelLimit ? FMath::Max(LevelLimit->Value, 0) : 0), NormalColor);
	}

	if (!Template->Description.IsEmpty())
	{
		AddSpace();
		AddLine(Template->Description.ToString(), NormalColor);
	}

	if (!bEquippable)
	{
		AddLimits(Template, Viewer);
	}
	AddTypeSpecific(Template);
	if (Cast<UMT2ItemBlendTemplate>(Template) && InstanceData)
	{
		const int32 Type = MT2ItemUtils::GetNumericSocket(*InstanceData, 0);
		const int32 Magnitude = MT2ItemUtils::GetNumericSocket(*InstanceData, 1);
		const int32 Seconds = MT2ItemUtils::GetNumericSocket(*InstanceData, 2);
		EMT2ItemBonusType Bonus;
		if (MT2ItemSemanticTypes::TryDecodeBonus(Type, Bonus) && Bonus != EMT2ItemBonusType::None && Magnitude > 0 && Seconds > 0)
		{
			AddLine(FormatApply(Type, Magnitude), PositiveColor);
			AddLine(FString::Printf(TEXT("Duration: %dm %ds"), Seconds / 60, Seconds % 60), NormalColor);
		}
	}
	{
		const auto* Seal = Cast<UMT2ItemUniqueSpecialRideTemplate>(Template);
		const auto* MountItem = Cast<UMT2MountItemTemplate>(Template);
		if (const FMT2ItemApply Bonus = Seal ? Seal->MountBonus : MountItem ? MountItem->MountBonus : FMT2ItemApply(); Bonus.Value != 0)
		{
			AddLine(FString::Printf(TEXT("While riding: %s"), *FormatApply(static_cast<int32>(Bonus.Type), Bonus.Value)), PositiveColor);
		}
	}
	if (FVector2D Position; InstanceData && Template->IsA<UMT2ItemUseTalismanTemplate>())
	{
		if (const FMT2QuestMapDefinition* Map = UMT2ItemUseTalismanTemplate::FindRememberedMap(*InstanceData, Position))
		{
			// Metres from the map's corner, as the original client shows them.
			const FVector2D Local = (Map->ToGlobalPosition(Position) - Map->GlobalOrigin) / 100.0;
			FString MapName = Map->MapId;
			for (TActorIterator<AMT2MapPresentationActor> It(GetWorld()); It; ++It)
			{
				if (It->MapIndex == Map->MapIndex && !It->MapName.IsEmpty()) { MapName = It->MapName; }
			}
			AddLine(FString::Printf(TEXT("%s (%d, %d)"), *MapName, FMath::FloorToInt32(Local.X), FMath::FloorToInt32(Local.Y)), NormalColor);
		}
	}
	AddLifetime(Template, InstanceData);
	if (Template->IsA<UMT2ItemDragonSoulTemplate>()) { AddDragonSoul(ExactVnum > 0 ? ExactVnum : Template->Vnum, InstanceData); }
	if (const auto* Elixir = Cast<UMT2ItemUseTimeChargePercentTemplate>(Template); Elixir && InstanceData)
	{
		AddLine(FString::Printf(TEXT("Charge: %d%%"), Elixir->GetCharge(*InstanceData)), PositiveColor);
	}
	const FString MaterialDescription = DescribeAccessoryMaterial(Template);
	if (!MaterialDescription.IsEmpty())
	{
		AddLine(MaterialDescription, NormalColor);
		const auto* Player = Viewer ? Cast<AMT2PlayerCharacter>(Viewer->GetPawn()) : nullptr;
		const auto* Inventory = Player ? Player->GetInventoryComponent() : nullptr;
		if (Inventory)
		{
			for (int32 Index = 0; Index < Inventory->GetEquipment().Num(); ++Index)
			{
				const auto& Worn = Inventory->GetEquipment()[Index];
				const auto* Target = MT2ItemUtils::ResolveTemplate(this,Worn.Vnum);
				const auto State = Inventory->GetEffectiveAccessoryState(Index);
				const auto* Use = Cast<UMT2ItemUseTemplate>(Template);
				if (Use && Use->UseSubType != EMT2UseSubType::AddAccessorySocket && MT2AccessorySockets::Compatible(Template,Target) && State.CurrentGrade < State.MaximumGrade)
				{
					AddLine(FString::Printf(TEXT("Next socket on %s:"), *MT2ItemUtils::GetDisplayName(Target,Worn.Vnum).ToString()),TitleColor);
					const FString Gains = AccessoryBonusLines(Target,State.CurrentGrade,State.CurrentGrade+1);
					AddLine(Gains.IsEmpty() ? TEXT("No intrinsic stat gain.") : Gains,PositiveColor);
				}
			}
		}
	}
	if (MT2AccessorySockets::IsAccessory(Template))
	{
		AddAccessorySockets(Template,AccessorySockets ? *AccessorySockets : FMT2AccessorySocketState());
	}
	if (const UMT2ItemAutoRecoveryTemplate* AutoRecovery =
		Cast<UMT2ItemAutoRecoveryTemplate>(Template))
	{
		const int32 Remaining = AutoRecoveryRemainingAmount >= 0
			? AutoRecoveryRemainingAmount : AutoRecovery->RecoveryCapacity;
		AddLine(FString::Printf(TEXT("Remaining %s: %s"),
			AutoRecovery->Resource == EMT2AutoRecoveryResource::Health ? TEXT("HP") : TEXT("MP"),
			*FText::AsNumber(Remaining).ToString()), PositiveColor);
	}
	if (Cast<UMT2ItemMetinStoneTemplate>(Template))
	{
		AddApplies(Template);
	}
	if (Bonuses)
	{
		const UMT2ItemBonusSettings* Settings = GetDefault<UMT2ItemBonusSettings>();
		const auto AddBonusGroup = [&](auto&& Predicate, bool bUseMaximumColor)
		{
			for (const FMT2ItemBonus& Bonus : *Bonuses)
			{
				if (!Bonus.IsValid() || !Predicate(Bonus))
				{
					continue;
				}
				const FLinearColor Color = bUseMaximumColor &&
					IsMaximumBonus(Template, Bonus, Settings)
					? MaxBonusColor
					: (Bonus.Value > 0 ? PositiveColor : NegativeColor);
				AddLine(FormatApply(Bonus.GetTypeId(), Bonus.Value), Color);
			}
		};

		// Old tooltip order: proto values/applies (already emitted by AddTypeSpecific), automatic
		// weapon addon values, normal attributes, then the two rare attributes.
		AddBonusGroup([&](const FMT2ItemBonus& Bonus)
		{
			return IsIntrinsicDamageBonus(Template, Bonus, Settings);
		}, false);
		AddBonusGroup([&](const FMT2ItemBonus& Bonus)
		{
			return Bonus.Kind == EMT2ItemBonusKind::Normal &&
				!IsIntrinsicDamageBonus(Template, Bonus, Settings);
		}, true);
		AddBonusGroup([](const FMT2ItemBonus& Bonus)
		{
			return Bonus.Kind == EMT2ItemBonusKind::Rare;
		}, true);
	}
	AddWearableRaces(Template);
	if (!MT2AccessorySockets::IsAccessory(Template)) { AddMetinSockets(MetinSockets); }

	// Shop price line, colored by affordability.
	if (ShopPrice >= 0)
	{
		AddSpace();
		const int64 Yang = Viewer ? Viewer->GetYang() : 0;
		AddLine(TEXT("Price: ") + FMT2UIStyle::Money(ShopPrice).ToString(),
			Yang >= ShopPrice ? PositiveColor : NegativeColor);
	}
}
