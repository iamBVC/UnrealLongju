/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "Skills/MT2SkillCastComponent.h"
#include "Items/Templates/MT2ItemWeaponTemplate.h"

#include "Config/MT2GameplaySettings.h"
#include "Fishing/MT2FishingComponent.h"
#include "Mining/MT2MiningComponent.h"

#include "Animation/AnimSequence.h"
#include "Animation/MT2AnimationMotionData.h"
#include "Characters/MT2PlayerCharacter.h"
#include "Combat/MT2CombatComponent.h"
#include "Components/MT2HealthComponent.h"
#include "Components/MT2ManaComponent.h"
#include "Components/MT2StatusEffectComponent.h"
#include "Core/MT2VnumRegistrySubsystem.h"
#include "Engine/World.h"
#include "Items/MT2InventoryComponent.h"
#include "Items/MT2ItemTemplate.h"
#include "Mounts/MT2MountComponent.h"
#include "Player/MT2PlayerState.h"
#include "Skills/MT2SkillComponent.h"
#include "Skills/MT2SkillDefinition.h"
#include "Skills/MT2SkillFormula.h"
#include "Skills/MT2SkillTypes.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogMT2Skill, Log, All);

UMT2SkillCastComponent::UMT2SkillCastComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

AMT2PlayerCharacter* UMT2SkillCastComponent::GetPlayer() const
{
	return Cast<AMT2PlayerCharacter>(GetOwner());
}

FMT2SkillCastResult UMT2SkillCastComponent::TryUseSkill(int32 SkillVnum)
{
	FMT2SkillCastResult Result;

	AMT2PlayerCharacter* Player = GetPlayer();
	if (Player && Player->GetMiningComponent()->HasPickaxeEquipped()) { return Result; }
	if (Player && Player->GetFishingComponent()->HasRodEquipped()) { return Result; }
	if (Player && Player->IsUnableToAct()) { return Result; }
	AMT2PlayerState* State = Player ? Player->GetPlayerState<AMT2PlayerState>() : nullptr;
	UMT2SkillComponent* Skills = State ? State->GetSkillComponent() : nullptr;
	const UMT2SkillDefinition* Definition = Skills ? Skills->FindSkillDefinition(SkillVnum) : nullptr;
	const int32 Level = Skills ? Skills->GetSkillLevel(SkillVnum) : 0;
	if (!Player || !Definition || Level <= 0)
	{
		return Result;
	}
	if (Definition->SkillType == EMT2SkillType::Horse)
	{
		if (!Player->GetMountComponent() || !Player->GetMountComponent()->CanUseHorseSkills())
		{
			Player->ClientNotifySkillDenied(SkillVnum, EMT2SkillDenyReason::MustRide);
			return Result;
		}
	}
	else if (Player->GetMountComponent() && Player->GetMountComponent()->IsMounted())
	{
		Player->ClientNotifySkillDenied(SkillVnum, EMT2SkillDenyReason::CannotUseMounted);
		return Result;
	}

	// Old client CanUseWeaponType: skills flagged WEAPON_LIMITATION only fire while the matching
	// weapon type is equipped (skilldesc WEAPON column, EWeaponSubTypes names).
	if (!PassesWeaponLimitation(Definition))
	{
		Player->ClientNotifySkillDenied(SkillVnum, EMT2SkillDenyReason::NotMatchableWeapon);
		return Result;
	}

	const bool bToggle = Definition->HasSkillFlag(EMT2SkillFlag::Toggle);
	UMT2StatusEffectComponent* StatusEffects = Player->GetStatusEffectComponent();

	// Toggle skills with the buff running simply turn off - no cost, no cooldown (old UseSkill).
	if (bToggle && StatusEffects && StatusEffects->RemoveEffectsByType(FMT2AffectIdentifier::FromSkillVnum(SkillVnum)) > 0)
	{
		return Result;
	}

	// Old AFF_TANHWAN_DASH: a charge skill is paid for when the run starts and hits for free when it arrives.
	const bool bCharge = Definition->HasClientAttribute(TEXT("CHARGE_ATTACK"));
	const bool bDashing = bCharge && StatusEffects &&
		StatusEffects->HasEffectType(FMT2AffectIdentifier::FromSkillVnum(SkillVnum));

	const double Now = GetWorld()->GetTimeSeconds();
	if (const double* NextUse = SkillCooldownUntil.Find(SkillVnum); !bDashing && NextUse && Now < *NextUse)
	{
		UE_LOG(LogMT2Skill, Verbose, TEXT("[MT2Skill] %d on cooldown for %.1fs more."),
			SkillVnum, *NextUse - Now);
		Player->ClientNotifySkillDenied(SkillVnum, EMT2SkillDenyReason::WaitCooltime);
		return Result;
	}
	// No skill may start while the previous one is still mid-animation (old IsUsingSkill). Sits after
	// the toggle-off return above, since toggling a buff off isn't a cast. Silent: this fires on
	// rapid presses and would just spam the "not yet" line.
	if (Now < SkillCastLockUntil)
	{
		UE_LOG(LogMT2Skill, Verbose, TEXT("[MT2Skill] %d blocked: cast in progress (%.2fs left)."),
			SkillVnum, SkillCastLockUntil - Now);
		return Result;
	}

	// The old client resolves the victim before it ever sends the skill, so a cast refused for
	// having no target costs nothing. This must stay ahead of the SP/HP charge and the cooldown
	// stamp below, or a denied cast would still spend both. It sits after the toggle-off above
	// because switching a buff back off never needs a target.
	if (!ResolveSkillTarget(Definition))
	{
		return Result;
	}

	AActor* SkillTarget = FindSkillTarget(Definition);
	Result.Target = SkillTarget;
	if (!Definition->HasSkillFlag(EMT2SkillFlag::Attack))
	{
		if (const AMT2CharacterBase* BuffTarget = Cast<AMT2CharacterBase>(SkillTarget))
		{
			StatusEffects = BuffTarget->GetStatusEffectComponent();
		}
	}

	// Old __ProcessEnemySkillTargetRange: too far away, the character walks up to the target first. Only a charge skill
	// is already paid for here, and its speed carries the run.
	const float Reach = GetTargetReach(Definition, SkillTarget);
	if (Reach > 0.0f && FVector::Dist2D(Player->GetActorLocation(), SkillTarget->GetActorLocation()) >= Reach)
	{
		Result.ApproachRange = Reach;
		if (!bCharge || bDashing) { return Result; }
	}

	// Legacy UseSkill: casting gives up the protection from monsters.
	Player->GetStatusEffectComponent()->RemoveEffectsByType(
		FMT2AffectIdentifier::FromBuiltin(EMT2BuiltinAffect::ReviveInvisible));

	// SP cost from the baked per-level curve (USE_HP_AS_COST skills pay HP instead).
	const float Cost = bDashing ? 0.0f : Definition->SPCostByLevel.GetRichCurveConst()->Eval(Level);
	if (Cost > 0.0f)
	{
		if (Definition->HasSkillFlag(EMT2SkillFlag::UseHPAsCost))
		{
			UMT2HealthComponent* Health = Player->GetHealthComponent();
			if (!Health || Health->GetHealth() <= Cost)
			{
				Player->ClientNotifySkillDenied(SkillVnum, EMT2SkillDenyReason::NotEnoughHP);
				return Result;
			}
			Health->SetHealth(Health->GetHealth() - Cost);
		}
		else
		{
			UMT2ManaComponent* Mana = Player->GetManaComponent();
			if (!Mana || Mana->GetMana() < Cost)
			{
				UE_LOG(LogMT2Skill, Display, TEXT("[MT2Skill] %d needs %.0f SP (have %.0f)."),
					SkillVnum, Cost, Mana ? Mana->GetMana() : 0.0f);
				Player->ClientNotifySkillDenied(SkillVnum, EMT2SkillDenyReason::NotEnoughSP);
				return Result;
			}
			Mana->SetMana(Mana->GetMana() - Cost);
		}
	}

	const float Cooldown = bDashing ? 0.0f : Definition->CooldownByLevel.GetRichCurveConst()->Eval(Level);
	if (Cooldown > 0.0f)
	{
		SkillCooldownUntil.Add(SkillVnum, Now + Cooldown);
		Player->ClientNotifySkillCooldown(SkillVnum, Cooldown);
	}

	// Buff applies become status effects keyed by the skill vnum, exactly like the old
	// AddAffect(dwVnum, bPointOn, ...). Toggles run infinite until switched off. The speed of a charge ends with its hit.
	if (bCharge && Result.ApproachRange <= 0.0f)
	{
		if (bDashing) { StatusEffects->RemoveEffectsByType(FMT2AffectIdentifier::FromSkillVnum(SkillVnum)); }
	}
	else if (StatusEffects)
	{
		const TMap<FString, double> Variables =
			Player->BuildSkillFormulaVariables(Definition, Level, EMT2SkillFormulaValue::Random);
		TArray<FMT2StatusEffect> PendingEffects;

		for (const FMT2SkillApplyDefinition& Apply : Definition->Applies)
		{
			if (Apply.PointOnName.IsEmpty())
			{
				continue;
			}
			if (Apply.bGrandMasterOnly &&
				Skills->GetSkillMastery(SkillVnum) < EMT2SkillMastery::GrandMaster)
			{
				continue;
			}

			double RuntimeValue = 0.0;
			const bool bEvaluatedValue = !Apply.ValueFormula.IsEmpty() &&
				MT2SkillFormula::Evaluate(Apply.ValueFormula, Variables, RuntimeValue);
			const float Value = bEvaluatedValue
				? static_cast<float>(RuntimeValue)
				: Apply.ValueByLevel.GetRichCurveConst()->Eval(Level);

			double RuntimeDuration = 0.0;
			const bool bEvaluatedDuration = !Apply.DurationFormula.IsEmpty() &&
				MT2SkillFormula::Evaluate(Apply.DurationFormula, Variables, RuntimeDuration);
			const float Duration = bEvaluatedDuration
				? static_cast<float>(RuntimeDuration)
				: Apply.DurationByLevel.GetRichCurveConst()->Eval(Level);

			const bool bStateOnly = Apply.PointOnName == TEXT("NONE") && Apply.AffectFlags != 0;
			const bool bToggleMarker = bToggle && Apply.PointOnName == TEXT("HP");
			const bool bStatApply = Apply.PointOnName != TEXT("NONE") &&
				Apply.PointOnName != TEXT("HP");
			if ((!bStateOnly && !bToggleMarker && !bStatApply) ||
				(!bStateOnly && !bToggleMarker && FMath::IsNearlyZero(Value)) ||
				(!bToggle && Duration <= 0.0f))
			{
				continue;
			}

			FMT2StatusEffect& Effect = PendingEffects.AddDefaulted_GetRef();
			Effect.Type = FMT2AffectIdentifier::FromSkillVnum(SkillVnum);
			Effect.ApplyType = Apply.ApplyType;
			Effect.ApplyValue = FMath::RoundToInt(Value);
			Effect.Flags = Apply.AffectFlags;
			Effect.RemainingSeconds = bToggle ? -1 : FMath::RoundToInt(Duration);
			Effect.bRemoveOnDeath = Apply.bRemoveOnDeath;
			// Show the skill's own icon in the status-effect bar. Skill icons are packed in an atlas, so
			// carry the atlas texture + the current grade's sub-region (the bar draws just that region).
			Effect.Icon = Definition->IconAtlas;
			const int32 IconGrade = FMath::Min(static_cast<int32>(Skills->GetSkillMastery(SkillVnum)), 2);
			const FMT2AtlasRect IconRegion = Definition->GetIconRegion(static_cast<EMT2SkillMastery>(IconGrade));
			Effect.IconRegion = FVector4(IconRegion.X, IconRegion.Y, IconRegion.Width, IconRegion.Height);
			if (Effect.Icon.IsNull() || !IconRegion.IsValid())
			{
				UE_LOG(LogMT2Skill, Warning,
					TEXT("[MT2Skill] Skill %d applies '%s', but has no valid status-bar icon."),
					SkillVnum, *Apply.PointOnName);
			}
		}

		if (!PendingEffects.IsEmpty())
		{
			// One skill may carry several applies (Berserk: attack + movement speed, Strong Body:
			// defence + movement penalty). Replace the old group, then keep every apply as a
			// separate record sharing one skill id; the UI deduplicates that id to one icon.
			StatusEffects->RemoveEffectsByType(FMT2AffectIdentifier::FromSkillVnum(SkillVnum));
			for (const FMT2StatusEffect& Effect : PendingEffects)
			{
				StatusEffects->AddEffect(Effect, false);
			}
		}
	}

	if (Result.ApproachRange > 0.0f) { return Result; }

	const int32 Grade = FMath::Min(static_cast<int32>(Skills->GetSkillMastery(SkillVnum)), 2);
	// Lock out other skills for the length of this one's cast animation, so they can't be chained
	// with no gap. Uses the same motion duration the animation multicast plays with.
	SkillCastLockUntil = Now + GetSkillCastDuration(Definition, Grade);
	Player->GetCombatComponent()->CancelPendingBasicAttackHits();

	// Old game: the damage lands at the motion's hit frame(s), not on cast - so schedule it rather
	// than applying it here.
	ScheduleSkillDamage(Definition, Level, Grade);

	Result.bCast = true;
	Result.MasteryGrade = Grade;
	return Result;
}

bool UMT2SkillCastComponent::PassesWeaponLimitation(const UMT2SkillDefinition* Definition) const
{
	if (!Definition->ClientAttributeNames.Contains(TEXT("WEAPON_LIMITATION")) ||
		Definition->WeaponLimitationNames.IsEmpty())
	{
		return true;
	}

	static const TMap<FString, EMT2WeaponSubType> WeaponSubTypes = {
		{TEXT("SWORD"), EMT2WeaponSubType::Sword}, {TEXT("DAGGER"), EMT2WeaponSubType::Dagger},
		{TEXT("DOUBLE_SWORD"), EMT2WeaponSubType::Dagger}, {TEXT("BOW"), EMT2WeaponSubType::Bow},
		{TEXT("TWO_HANDED"), EMT2WeaponSubType::TwoHanded}, {TEXT("BELL"), EMT2WeaponSubType::Bell},
		{TEXT("FAN"), EMT2WeaponSubType::Fan}, {TEXT("ARROW"), EMT2WeaponSubType::Arrow}};

	EMT2WeaponSubType EquippedSubType = EMT2WeaponSubType::None;
	const AMT2PlayerCharacter* Player = GetPlayer();
	const UMT2InventoryComponent* Inventory = Player ? Player->GetInventoryComponent() : nullptr;
	static const TArray<FMT2ItemSlot> EmptyEquipment;
	const TArray<FMT2ItemSlot>& Equipment = Inventory ? Inventory->GetEquipment() : EmptyEquipment;
	// Old EWearPositions: WEAR_BODY=0 ... WEAR_WEAPON=4.
	constexpr int32 WearWeapon = 4;
	if (Equipment.IsValidIndex(WearWeapon) && !Equipment[WearWeapon].IsEmpty())
	{
		UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
		UMT2VnumRegistrySubsystem* Registry = GameInstance
			? GameInstance->GetSubsystem<UMT2VnumRegistrySubsystem>() : nullptr;
		const TSubclassOf<UMT2ItemTemplate> TemplateClass = Registry
			? Registry->ResolveItemTemplateClass(Equipment[WearWeapon].Vnum) : nullptr;
		if (const UMT2ItemWeaponTemplate* Weapon =
			Cast<UMT2ItemWeaponTemplate>(TemplateClass.GetDefaultObject()))
		{
			EquippedSubType = Weapon->WeaponSubType;
		}
	}

	TArray<FString> AllowedNames;
	Definition->WeaponLimitationNames.ParseIntoArray(AllowedNames, TEXT("|"));
	bool bWeaponAllowed = false;
	for (FString Name : AllowedNames)
	{
		Name.TrimStartAndEndInline();
		if (Name == TEXT("EMPTY_HAND"))
		{
			bWeaponAllowed |= EquippedSubType == EMT2WeaponSubType::None;
		}
		else if (const EMT2WeaponSubType* SubType = WeaponSubTypes.Find(Name))
		{
			bWeaponAllowed |= EquippedSubType == *SubType;
		}
	}
	if (!bWeaponAllowed)
	{
		UE_LOG(LogMT2Skill, Display, TEXT("[MT2Skill] %d needs weapon [%s] (equipped subtype %d)."),
			Definition->Vnum, *Definition->WeaponLimitationNames, EquippedSubType);
	}
	return bWeaponAllowed;
}

void UMT2SkillCastComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		for (FTimerHandle& Handle : PendingDamageTimers) { World->GetTimerManager().ClearTimer(Handle); }
	}
	PendingDamageTimers.Reset();
	Super::EndPlay(EndPlayReason);
}

void UMT2SkillCastComponent::ScheduleSkillDamage(
	const UMT2SkillDefinition* Definition, int32 Level, int32 MasteryGrade)
{
	UWorld* World = GetWorld();
	AMT2PlayerCharacter* Player = GetPlayer();
	if (!World || !Player || !Definition)
	{
		return;
	}
	// Only ATTACK skills deal damage at a hit frame; buffs already applied their effect on cast.
	if (!Definition->HasSkillFlag(EMT2SkillFlag::Attack))
	{
		return;
	}
	// The cast lock guarantees no two casts overlap, but clear any stragglers to be safe.
	for (FTimerHandle& Handle : PendingDamageTimers)
	{
		World->GetTimerManager().ClearTimer(Handle);
	}
	PendingDamageTimers.Reset();

	// Hit frames come from the cast animation's .msa (one per SPECIAL_ATTACKING event). With none
	// recorded (a buff, or a skill not yet re-imported) fall back to a single hit partway through
	// the motion so the skill still deals its damage.
	const bool bFemale = Player->GetPlayerState<AMT2PlayerState>()
		&& Player->GetPlayerState<AMT2PlayerState>()->GetCharacterAppearance().Sex == EMT2CharacterSex::Female;
	UAnimSequence* CastAnimation =
		Cast<UAnimSequence>(Definition->GetCastAnimation(static_cast<EMT2SkillMastery>(MasteryGrade), bFemale).LoadSynchronous());
	const UMT2AnimationMotionData* MotionData =
		CastAnimation ? CastAnimation->GetAssetUserData<UMT2AnimationMotionData>() : nullptr;

	TArray<FMT2MotionAttackEvent> HitEvents;
	if (MotionData && !MotionData->AttackEvents.IsEmpty())
	{
		HitEvents = MotionData->AttackEvents;
	}
	else
	{
		TArray<float> HitTimes = MotionData ? MotionData->AttackHitTimes : TArray<float>();
		if (HitTimes.IsEmpty()) { HitTimes.Add(GetSkillCastDuration(Definition, MasteryGrade) * FallbackHitTimeFraction); }
		for (float HitTime : HitTimes)
		{
			FMT2MotionAttackEvent& Event = HitEvents.AddDefaulted_GetRef();
			Event.TimeSeconds = HitTime;
			Event.ExternalForce = MotionData ? MotionData->ExternalForce : 0.f;
			Event.HittingType = MotionData ? MotionData->HittingType : EMT2MotionHittingType::Normal;
		}
	}

	for (const FMT2MotionAttackEvent& Event : HitEvents)
	{
		if (!FMath::IsFinite(Event.TimeSeconds) || Event.TimeSeconds < 0.f) { continue; }
		FTimerHandle& Handle = PendingDamageTimers.AddDefaulted_GetRef();
		// Definition is a stable skill-definition object; Level is captured by value. The weak lambda
		// no-ops if the player/component is torn down before the hit lands.
		World->GetTimerManager().SetTimer(
			Handle,
			FTimerDelegate::CreateWeakLambda(this, [this, Definition, Level, Event]()
			{
				ApplySkillDamageToTargets(Definition, Level, Event);
			}),
			FMath::Max(Event.TimeSeconds, UE_SMALL_NUMBER),
			false);
	}
}

float UMT2SkillCastComponent::GetSkillCastDuration(
	const UMT2SkillDefinition* Definition, int32 MasteryGrade) const
{
	// A short floor so even a skill with no cast animation still spaces out presses.
	const float MinCastLock = UMT2GameplaySettings::Get().SkillMinimumCastLockSeconds;
	const AMT2PlayerCharacter* Player = GetPlayer();
	const AMT2PlayerState* State = Player ? Player->GetPlayerState<AMT2PlayerState>() : nullptr;
	if (!Definition)
	{
		return MinCastLock;
	}
	const bool bFemale = State && State->GetCharacterAppearance().Sex == EMT2CharacterSex::Female;
	UAnimSequence* CastAnimation =
		Cast<UAnimSequence>(Definition->GetCastAnimation(static_cast<EMT2SkillMastery>(MasteryGrade), bFemale).LoadSynchronous());
	if (!CastAnimation)
	{
		return MinCastLock;
	}
	// Prefer the baked .msa motion duration (what the multicast uses); fall back to the clip length.
	const UMT2AnimationMotionData* MotionData =
		CastAnimation->GetAssetUserData<UMT2AnimationMotionData>();
	const float Duration = MotionData && MotionData->MotionDuration > UE_SMALL_NUMBER
		? MotionData->MotionDuration : CastAnimation->GetPlayLength();
	return FMath::Max(Duration, MinCastLock);
}

bool UMT2SkillCastComponent::ResolveSkillTarget(const UMT2SkillDefinition* Definition)
{
	AMT2PlayerCharacter* Player = GetPlayer();
	UMT2CombatComponent* Combat = Player ? Player->GetCombatComponent() : nullptr;
	if (!Combat)
	{
		return false;
	}
	// Old client __RunUseSkill, in order:
	//   target already selected              -> use it
	//   SEARCH_TARGET                        -> auto-pick the front instance, else NEED_TARGET error
	//   CAN_USE_FOR_ME (or a SELFONLY skill) -> cast on yourself, no victim needed
	//   NEED_TARGET                          -> NEED_TARGET error
	//   otherwise                            -> no victim required (buffs, splash around self)
	if (Combat->GetSelectedTarget())
	{
		return true;
	}
	if (Definition->HasClientAttribute(TEXT("SEARCH_TARGET")))
	{
		// Old NEW_GetFrontInstance(&target, 2000.0f).
		if (AActor* Front = Combat->FindFrontTarget(2000.0f))
		{
			Combat->SetSelectedTarget(Front);
			return true;
		}
		Player->ClientNotifySkillDenied(Definition->Vnum, EMT2SkillDenyReason::NeedTarget);
		return false;
	}
	if (Definition->HasClientAttribute(TEXT("CAN_USE_FOR_ME")) ||
		Definition->HasSkillFlag(EMT2SkillFlag::SelfOnly))
	{
		return true;
	}
	if (Definition->HasClientAttribute(TEXT("NEED_TARGET")))
	{
		Player->ClientNotifySkillDenied(Definition->Vnum, EMT2SkillDenyReason::NeedTarget);
		return false;
	}
	return true;
}

AActor* UMT2SkillCastComponent::FindSkillTarget(const UMT2SkillDefinition* Definition) const
{
	AMT2PlayerCharacter* Player = GetPlayer();
	const UMT2CombatComponent* Combat = Player ? Player->GetCombatComponent() : nullptr;
	AActor* Selected = Combat ? Combat->GetSelectedTarget() : nullptr;
	if (Definition->HasSkillFlag(EMT2SkillFlag::Attack)) { return Selected; }
	// Only players who are no enemies can be helped; with anything else selected the caster is meant.
	const bool bFriend = !Definition->HasSkillFlag(EMT2SkillFlag::SelfOnly) &&
		Cast<AMT2PlayerCharacter>(Selected) && !Player->IsHostileTo(Selected);
	return bFriend ? Selected : Player;
}

float UMT2SkillCastComponent::GetTargetReach(const UMT2SkillDefinition* Definition, const AActor* Target) const
{
	const AMT2PlayerCharacter* Player = GetPlayer();
	if (!Player || !Target || Target == Player ||
		(Definition->HasSkillFlag(EMT2SkillFlag::Attack) && !Player->IsHostileTo(Target)))
	{
		return 0.0f;
	}
	// Any other skill works where the caster stands, whatever is selected.
	const bool bAimed = Definition->HasClientAttribute(TEXT("NEED_TARGET")) || Definition->HasClientAttribute(TEXT("SEARCH_TARGET")) ||
		Definition->HasClientAttribute(TEXT("CAN_CHANGE_DIRECTION"));
	if (!bAimed) { return 0.0f; }
	constexpr float MeleeReach = 170.0f; // Old MELEE_SKILL_TARGET_RANGE.
	const bool bMelee = Definition->HasClientAttribute(TEXT("CHARGE_ATTACK")) || Definition->HasClientAttribute(TEXT("MELEE_ATTACK"));
	const float Reach = bMelee ? MeleeReach : Definition->TargetRange;
	if (Reach <= 0.0f) { return 0.0f; }
	// Something big keeps the character further away than that.
	constexpr float Gap = 30.0f;
	return FMath::Max(Reach, Player->GetSimpleCollisionRadius() + Target->GetSimpleCollisionRadius() + Gap);
}

void UMT2SkillCastComponent::ApplySkillDamageToTargets(
	const UMT2SkillDefinition* Definition, int32 Level, const FMT2MotionAttackEvent& HitEvent)
{
	AMT2PlayerCharacter* Player = GetPlayer();
	UMT2CombatComponent* Combat = Player ? Player->GetCombatComponent() : nullptr;
	if (!Combat)
	{
		return;
	}
	// A caster who died between cast and hit frame deals no damage (the old motion is interrupted).
	if (const UMT2HealthComponent* Health = Player->GetHealthComponent(); Health && Health->IsDead())
	{
		return;
	}
	// Old ComputeSkill: only ATTACK skills whose point is HP with a negative amount deal damage.
	if (!Definition->HasSkillFlag(EMT2SkillFlag::Attack))
	{
		return;
	}
	const FMT2SkillApplyDefinition* DamageApply = Definition->Applies.FindByPredicate(
		[](const FMT2SkillApplyDefinition& Apply) { return Apply.PointOnName == TEXT("HP"); });
	if (!DamageApply || DamageApply->ValueFormula.IsEmpty())
	{
		UE_LOG(LogMT2Skill, Verbose,
			TEXT("[MT2Skill] %d: no HP apply, nothing to damage."), Definition->Vnum);
		return;
	}

	// ResolveSkillTarget already refused the cast if this skill needed a victim and had none, so a
	// null target here just means a skill that does not need one (a self buff, or a splash).
	AActor* Target = Combat->GetSelectedTarget();
	// Old ComputeSkill: posTarget is the victim's position, or the caster's own when there is no
	// victim - which is what lets a SPLASH skill hit everything around you with nothing targeted.
	const bool bSplash = Definition->HasSkillFlag(EMT2SkillFlag::Splash) && Definition->SplashRange > 0.0f;
	if (!Target && !bSplash)
	{
		return;
	}
	// The old server re-checks the range with 50cm of slack before computing. TargetRange is 0 on
	// most protos (melee skills rely on the attack's own reach), so fall back to a normal swing.
	const float MaxRange = FMath::Max(Definition->TargetRange > 0.0f ? Definition->TargetRange : 300.0f,
		GetTargetReach(Definition, Target)) + 50.0f;
	if (Target && FVector::Dist2D(Player->GetActorLocation(), Target->GetActorLocation()) > MaxRange)
	{
		UE_LOG(LogMT2Skill, Display,
			TEXT("[MT2Skill] %d: target further than %.0f, no damage dealt."), Definition->Vnum, MaxRange);
		return;
	}

	const TMap<FString, double> Variables =
		Player->BuildSkillFormulaVariables(Definition, Level, EMT2SkillFormulaValue::Random);

	double Amount = 0.0;
	if (!MT2SkillFormula::Evaluate(DamageApply->ValueFormula, Variables, Amount))
	{
		UE_LOG(LogMT2Skill, Warning, TEXT("[MT2Skill] %d: could not evaluate '%s'"),
			Definition->Vnum, *DamageApply->ValueFormula);
		return;
	}
	// An HP poly only means damage while it is negative; a positive one is a heal (old ComputeSkill,
	// and the same rule the tooltip prints). Taking the magnitude unconditionally would turn a heal
	// into a hit.
	if (Amount >= 0.0)
	{
		return;
	}
	const float Damage = static_cast<float>(-Amount);
	float SkillKnockback = 0.f;
	// ActorInstanceSync::__Push uses SetBlendingPosition's authored one-second default.
	float KnockbackDuration = 1.f;
	EMT2MotionHittingType HittingType = HitEvent.HittingType;
	const bool bCrush = Definition->HasSkillFlag(EMT2SkillFlag::Crush) || Definition->HasSkillFlag(EMT2SkillFlag::CrushLong);
	if (bCrush)
	{
		SkillKnockback = Definition->HasSkillFlag(EMT2SkillFlag::CrushLong) ? 400.f : 200.f;
		// Sync pushes longer than 150 units queue front knockdown + stand-up in the old client.
		HittingType = EMT2MotionHittingType::Knockdown;
	}
	else
	{
		SkillKnockback = HittingType != EMT2MotionHittingType::None ? UMT2CombatComponent::MotionKnockbackDistance(HitEvent.ExternalForce) : 0.f;
		KnockbackDuration = UMT2GameplaySettings::Get().CombatKnockbackDurationSeconds;
	}

	// Old ComputeSkill: a SPLASH skill runs FuncSplashDamage over everything around posTarget,
	// capped by lMaxHit. Everything else hits the single target.
	TArray<AActor*> Victims;
	if (bSplash)
	{
		const FVector SplashCenter = Target ? Target->GetActorLocation() : Player->GetActorLocation();
		Victims = Combat->FindSplashTargets(SplashCenter, Definition->SplashRange, Definition->MaxHits);
	}
	if (Victims.IsEmpty() && Target)
	{
		Victims.Add(Target);
	}

	for (AActor* Victim : Victims)
	{
		// The CRUSH slide belongs to the cast, so every victim of the splash gets it.
		Combat->SetPendingKnockback(SkillKnockback, KnockbackDuration, bCrush && Definition->Vnum == 137, HittingType, bCrush);
		Combat->ApplySkillDamage(Victim, Damage);
	}
	Combat->SetPendingKnockback(0.0f);
}
