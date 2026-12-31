/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "Combat/MT2CombatComponent.h"
#include "Animation/AnimSequence.h"
#include "Animation/MT2AnimationMotionData.h"
#include "Config/MT2GameplaySettings.h"

#include "Abilities/Effects/MT2DamageGameplayEffect.h"
#include "Abilities/MT2GameplayTags.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Components/CapsuleComponent.h"
#include "Components/MT2HealthComponent.h"
#include "Components/MT2StatusEffectComponent.h"
#include "Characters/MT2PlayerCharacter.h"
#include "Core/MT2VnumRegistrySubsystem.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Marriage/MT2MarriageSubsystem.h"
#include "Mobs/MT2Mob.h"
#include "Mobs/MT2MobAIComponent.h"
#include "Characters/MT2CharacterBase.h"
#include "Net/UnrealNetwork.h"
#include "Player/MT2PlayerState.h"
#include "Duel/MT2DuelComponent.h"
#include "Stats/MT2CombatStatsComponent.h"
#include "Stats/MT2PlayerStatFormula.h"
#include "Stats/MT2PrimaryStatsComponent.h"
#include "Skills/MT2SkillComponent.h"
#include "Skills/MT2SkillDefinition.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogMT2Combat, Log, All);

namespace
{
	constexpr EMT2ItemBonusType ApplyCriticalChance = EMT2ItemBonusType::CriticalChance;
	constexpr EMT2ItemBonusType ApplyPenetratingChance = EMT2ItemBonusType::PenetratingChance;
	constexpr EMT2ItemBonusType ApplyCriticalResistance = EMT2ItemBonusType::AntiCriticalChance;
	constexpr EMT2ItemBonusType ApplyPenetratingResistance = EMT2ItemBonusType::AntiPenetratingChance;

	struct FResolvedSpecialDamage
	{
		float Damage = 0.0f;
		EMT2DamageDisplayType DisplayType = EMT2DamageDisplayType::Normal;
	};

	struct FResolvedPolymorphCombatState
	{
		const AMT2Mob* MobDefaults = nullptr;
		FMT2PrimaryStats PrimaryStats;
		int32 PowerPercent = 0;
		explicit operator bool() const { return MobDefaults != nullptr; }
	};

	FResolvedPolymorphCombatState ResolvePolymorphCombatState(const AMT2PlayerCharacter* Player)
	{
		FResolvedPolymorphCombatState Result;
		const UMT2StatusEffectComponent* Effects = Player ? Player->GetStatusEffectComponent() : nullptr;
		const FMT2AffectIdentifier Polymorph =
			FMT2AffectIdentifier::FromBuiltin(EMT2BuiltinAffect::Polymorph);
		const FMT2StatusEffect* Transform = Effects
			? Effects->GetEffects().FindByPredicate([Polymorph](const FMT2StatusEffect& Effect)
				{ return Effect.Type == Polymorph && Effect.ApplyType == EMT2ItemBonusType::None; })
			: nullptr;
		if (!Transform || Transform->ApplyValue <= 0 || !Player->GetGameInstance())
		{
			return Result;
		}

		UMT2VnumRegistrySubsystem* Registry =
			Player->GetGameInstance()->GetSubsystem<UMT2VnumRegistrySubsystem>();
		const TSubclassOf<AMT2Mob> MobClass = Registry
			? Registry->ResolveMobClass(Transform->ApplyValue) : nullptr;
		Result.MobDefaults = MobClass ? MobClass->GetDefaultObject<AMT2Mob>() : nullptr;
		const AMT2PlayerState* State = Player->GetPlayerState<AMT2PlayerState>();
		const UMT2SkillComponent* Skills = State ? State->GetSkillComponent() : nullptr;
		const UMT2SkillDefinition* PolymorphSkill = UMT2GameplaySettings::Get().GetPolymorphSkillDefinition();
		const int32 SkillLevel = Skills && PolymorphSkill && PolymorphSkill->Vnum > 0
			? Skills->GetSkillLevel(PolymorphSkill->Vnum) : 0;
		Result.PowerPercent = UMT2GameplaySettings::Get().GetPolymorphPowerPercent(SkillLevel);
		if (Result.MobDefaults)
		{
			const UMT2PrimaryStatsComponent* MobPrimary = Result.MobDefaults->GetPrimaryStatsComponent();
			const FMT2PrimaryStats MobStats = MobPrimary ? MobPrimary->GetCalculatedStats() : FMT2PrimaryStats();
			const EMT2SkillGroup Group = Skills ? Skills->GetSkillGroup() : EMT2SkillGroup::None;
			Result.PrimaryStats = MT2PlayerStatFormula::CalculatePolymorphStats(
				State ? State->GetCharacterAppearance().Race : EMT2CharacterRace::Warrior,
				Group, Player->GetCalculatedPrimaryStats(), MobStats, Result.PowerPercent);
		}
		return Result;
	}

	int32 GetMarriageBonus(const AMT2PlayerCharacter* Player, EMT2MarriageBonus Bonus)
	{
		UMT2MarriageSubsystem* Marriages = UMT2MarriageSubsystem::Get(Player);
		return Marriages ? Marriages->GetBonus(Player, Bonus) : 0;
	}

	// Legacy CalcAttBonus: couple jewels work between a player and a monster, on either side.
	float ApplyMarriageToAttack(const AActor* Attacker, const AActor* Victim, float Damage)
	{
		const AMT2PlayerCharacter* AttackingPlayer = Cast<AMT2PlayerCharacter>(Attacker);
		const AMT2PlayerCharacter* VictimPlayer = Cast<AMT2PlayerCharacter>(Victim);
		if (AttackingPlayer && !VictimPlayer)
		{
			return Damage + GetMarriageBonus(AttackingPlayer, EMT2MarriageBonus::Attack);
		}
		if (VictimPlayer && !AttackingPlayer)
		{
			return Damage * (100 + GetMarriageBonus(VictimPlayer, EMT2MarriageBonus::DamageTaken)) / 100.0f;
		}
		return Damage;
	}

	int32 ResolveProcChance(int32 Chance, int32 Resistance, bool bSkillDamage)
	{
		// The old server reduces critical/penetrating chance for melee/range/magic skills, while
		// normal attacks use the displayed item chance directly.
		if (bSkillDamage)
		{
			Chance = Chance >= 10 ? 5 + (Chance - 10) / 4 : Chance / 2;
		}
		return FMath::Clamp(Chance - Resistance, 0, 100);
	}

	FResolvedSpecialDamage ResolveSpecialDamage(const AMT2PlayerCharacter* Attacker,
		const AMT2PlayerCharacter* Defender, float PostDefenseDamage, float Defense,
		bool bSkillDamage, EMT2DamageDisplayType DefaultDisplayType)
	{
		FResolvedSpecialDamage Result{PostDefenseDamage, DefaultDisplayType};
		if (!Attacker || DefaultDisplayType == EMT2DamageDisplayType::Poison)
		{
			return Result;
		}

		const int32 CriticalResistance = Defender
			? Defender->GetItemApplyBonus(ApplyCriticalResistance) : 0;
		const int32 PenetratingResistance = Defender
			? Defender->GetItemApplyBonus(ApplyPenetratingResistance) : 0;
		// Couple jewels do not work between players.
		const int32 CriticalChance = ResolveProcChance(Attacker->GetItemApplyBonus(ApplyCriticalChance) +
			(Defender ? 0 : GetMarriageBonus(Attacker, EMT2MarriageBonus::CriticalChance)), CriticalResistance, bSkillDamage);
		const int32 PenetratingChance = ResolveProcChance(Attacker->GetItemApplyBonus(ApplyPenetratingChance) +
			(Defender ? 0 : GetMarriageBonus(Attacker, EMT2MarriageBonus::PenetratingChance)), PenetratingResistance, bSkillDamage);

		const bool bCritical = CriticalChance > 0 && FMath::RandRange(1, 100) <= CriticalChance;
		const bool bPenetrating = PenetratingChance > 0 && FMath::RandRange(1, 100) <= PenetratingChance;
		if (bCritical)
		{
			Result.Damage *= 2.0f;
		}
		if (bPenetrating)
		{
			// Damage is already post-defense here. Adding defense back reproduces the old
			// penetrating-hit rule without running a second damage calculation.
			Result.Damage += Defense;
		}
		// Old CHARACTER::Damage adds POINT_MALL_ATTBONUS to the finished damage, 300 points at most.
		if (const int32 AttackBonus = Attacker->GetItemApplyBonus(EMT2ItemBonusType::MallAttackBonus); AttackBonus > 0)
		{
			Result.Damage += FMath::Min(300.0f, FMath::FloorToFloat(Result.Damage * AttackBonus / 100.0f));
		}

		Result.DisplayType = bCritical && bPenetrating ? EMT2DamageDisplayType::CriticalPenetrating
			: bCritical ? EMT2DamageDisplayType::Critical
			: bPenetrating ? EMT2DamageDisplayType::Penetrating : DefaultDisplayType;
		return Result;
	}

	// The old flat +50 assumed human chest height, which put the trace point above (or through) the
	// capsule entirely for small creatures like mob 101 - use the actual capsule height instead so
	// this scales correctly for any character size.
	float GetTraceHeight(const AActor* Actor)
	{
		if (const ACharacter* Character = Cast<ACharacter>(Actor))
		{
			if (const UCapsuleComponent* Capsule = Character->GetCapsuleComponent())
			{
				return Capsule->GetScaledCapsuleHalfHeight();
			}
		}
		return 50.0f;
	}

	// Half-width of a target, so a swing that reaches its edge counts as reaching it.
	float GetTraceRadius(const AActor* Actor)
	{
		if (const ACharacter* Character = Cast<ACharacter>(Actor))
		{
			if (const UCapsuleComponent* Capsule = Character->GetCapsuleComponent())
			{
				return Capsule->GetScaledCapsuleRadius();
			}
		}
		return 34.0f;
	}
}

UMT2CombatComponent::UMT2CombatComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	DamageEffectClass = UMT2DamageGameplayEffect::StaticClass();
	// Needed for ServerSetSelectedTarget below to route through the owner's connection.
	SetIsReplicatedByDefault(true);
}

AActor* UMT2CombatComponent::PerformBasicAttack()
{
	AActor* OwnerActor = GetOwner();
	if (!OwnerActor)
	{
		return nullptr;
	}

	SetPendingKnockback(0);
	CurrentComboIndex = AdvanceBasicAttackCombo();
	LastAttackTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	CurrentAttackInputWindow = BasicAttackInterval;
	CurrentAttackWorldAdvance = FVector::ZeroVector;
	if (const AMT2PlayerCharacter* Player = Cast<AMT2PlayerCharacter>(OwnerActor); Player && Player->HasAuthority())
	{
		// Legacy OnMove: attacking gives up the protection from monsters.
		Player->GetStatusEffectComponent()->RemoveEffectsByType(
			FMT2AffectIdentifier::FromBuiltin(EMT2BuiltinAffect::ReviveInvisible));
	}
	OnBasicAttackPerformed.Broadcast(CurrentComboIndex);
	if (OwnerActor->HasAuthority() && ScheduleBasicAttackHits(nullptr, false))
	{
		const TArray<AActor*> PreviewTargets = FindBasicAttackTargets();
		SetPendingKnockback(0);
		return PreviewTargets.IsEmpty() ? nullptr : PreviewTargets[0];
	}

	// One swing hits everything in its arc, like the old client's per-instance collision loop.
	// The knockback is a property of the swing, so every victim it lands on gets it.
	const TArray<AActor*> TargetActors = FindBasicAttackTargets();
	const float SwingKnockback = PendingKnockbackDistance;
	const float SwingDuration = PendingKnockbackDuration;
	const EMT2MotionHittingType SwingHittingType = PendingHittingType;
	AActor* PrimaryTarget = nullptr;
	for (AActor* TargetActor : TargetActors)
	{
		SetPendingKnockback(SwingKnockback, SwingDuration, false, SwingHittingType);
		if (ApplyBasicAttackDamage(TargetActor) && !PrimaryTarget)
		{
			PrimaryTarget = TargetActor;
		}
	}
	SetPendingKnockback(0);

	UE_LOG(LogMT2Combat, Warning, TEXT("[MT2Attack] PerformBasicAttack Owner='%s' HasAuthority=%s Hits=%d Primary='%s'"),
		*GetNameSafe(OwnerActor),
		OwnerActor->HasAuthority() ? TEXT("true") : TEXT("false"),
		TargetActors.Num(),
		*GetNameSafe(PrimaryTarget));
	return PrimaryTarget;
}

bool UMT2CombatComponent::PerformBasicAttackOnTarget(AActor* TargetActor, float ExternalForce, EMT2MotionHittingType HittingType)
{
	AActor* OwnerActor = GetOwner();
	if (!OwnerActor || !OwnerActor->HasAuthority() || !TargetActor)
	{
		return false;
	}

	const double CurrentTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	SetPendingKnockback(MotionKnockbackDistance(ExternalForce),
		UMT2GameplaySettings::Get().CombatKnockbackDurationSeconds, false, HittingType);
	if (CurrentTime - LastAttackTime > ComboResetDelay)
	{
		CurrentComboIndex = INDEX_NONE;
	}
	CurrentComboIndex = AdvanceBasicAttackCombo();
	LastAttackTime = CurrentTime;
	CurrentAttackInputWindow = BasicAttackInterval;
	CurrentAttackWorldAdvance = FVector::ZeroVector;
	OnBasicAttackPerformed.Broadcast(CurrentComboIndex);
	if (ScheduleBasicAttackHits(TargetActor, true))
	{
		SetPendingKnockback(0);
		return true; // Swing accepted; actual hit/reaction is resolved at the authored event.
	}
	const bool bHit = ApplyBasicAttackDamage(TargetActor);
	SetPendingKnockback(0);
	return bHit;
}

void UMT2CombatComponent::SetBasicAttackMotion(UAnimSequence* Sequence, float PlayRate)
{
	BasicAttackMotion = Sequence;
	BasicAttackPlayRate = FMath::IsFinite(PlayRate) && PlayRate > 0.f ? PlayRate : 1.f;
}

void UMT2CombatComponent::CancelPendingBasicAttackHits()
{
	if (UWorld* World = GetWorld())
	{
		for (FTimerHandle& Handle : BasicAttackHitTimers) { World->GetTimerManager().ClearTimer(Handle); }
	}
	BasicAttackHitTimers.Reset();
}

void UMT2CombatComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	CancelPendingBasicAttackHits();
	StopBasicAttackLoop();
	Super::EndPlay(EndPlayReason);
}

bool UMT2CombatComponent::ScheduleBasicAttackHits(AActor* TargetActor, bool bSingleTarget)
{
	CancelPendingBasicAttackHits();
	UAnimSequence* Sequence = BasicAttackMotion.Get();
	const auto* Data = Sequence ? Sequence->GetAssetUserData<UMT2AnimationMotionData>() : nullptr;
	if (!Data || Data->AttackEvents.IsEmpty() || !GetWorld()) { return false; }
	// A new motion intercepts the previous one; releasing attack input alone does not cancel a swing.
	for (const FMT2MotionAttackEvent& Event : Data->AttackEvents)
	{
		if (!FMath::IsFinite(Event.TimeSeconds) || Event.TimeSeconds < 0.f || Event.HittingType == EMT2MotionHittingType::None) { continue; }
		const TWeakObjectPtr<AActor> WeakTarget(TargetActor);
		if (Event.TimeSeconds == 0.f)
		{
			ExecuteBasicAttackHit(Event, WeakTarget, bSingleTarget);
			continue;
		}
		FTimerHandle& Handle = BasicAttackHitTimers.AddDefaulted_GetRef();
		GetWorld()->GetTimerManager().SetTimer(Handle,
			FTimerDelegate::CreateWeakLambda(this, [this, Event, WeakTarget, bSingleTarget]()
			{
				ExecuteBasicAttackHit(Event, WeakTarget, bSingleTarget);
			}), Event.TimeSeconds / BasicAttackPlayRate, false);
	}
	return true;
}

void UMT2CombatComponent::ExecuteBasicAttackHit(FMT2MotionAttackEvent Event, TWeakObjectPtr<AActor> TargetActor, bool bSingleTarget)
{
	const auto* Character = Cast<AMT2CharacterBase>(GetOwner());
	if (!Character || !Character->HasAuthority() || Character->GetHealthComponent()->IsDead() || Character->IsUnableToAct()) { return; }
	if (const auto* Mob = Cast<AMT2Mob>(Character); Mob && Mob->IsKnockdownMotionLocked()) { return; }
	// Re-query the current world, not victims frozen at swing start. Damage retains its PvP gate.
	TArray<AActor*> Targets = FindBasicAttackTargets();
	if (bSingleTarget)
	{
		AActor* Target = TargetActor.Get();
		if (!Target || !Targets.Contains(Target)) { return; }
		Targets = {Target};
	}
	for (AActor* Target : Targets)
	{
		SetPendingKnockback(MotionKnockbackDistance(Event.ExternalForce),
			UMT2GameplaySettings::Get().CombatKnockbackDurationSeconds, false, Event.HittingType);
		ApplyBasicAttackDamage(Target);
	}
	SetPendingKnockback(0);
}

void UMT2CombatComponent::ConfigureBasicAttack(
	float Range, float Radius, float Damage, float Interval, int32 ComboLength)
{
	BasicAttackRange = FMath::Max(Range, 0.0f);
	BasicAttackRadius = FMath::Max(Radius, 0.0f);
	BasicAttackDamage = FMath::Max(Damage, 0.0f);
	BasicAttackInterval = FMath::Max(Interval, 0.05f);
	CurrentAttackInputWindow = BasicAttackInterval;
	BasicAttackComboLength = FMath::Max(ComboLength, 1);
	BasicAttackComboLoopStartIndex = FMath::Clamp(
		BasicAttackComboLoopStartIndex, 0, BasicAttackComboLength - 1);
}

void UMT2CombatComponent::ConfigureBasicAttackCombo(int32 ComboLength, int32 LoopStartIndex)
{
	BasicAttackComboLength = FMath::Max(ComboLength, 1);
	BasicAttackComboLoopStartIndex = FMath::Clamp(LoopStartIndex, 0, BasicAttackComboLength - 1);
	if (CurrentComboIndex >= BasicAttackComboLength)
	{
		ResetBasicAttackCombo();
	}
}

bool UMT2CombatComponent::ApplyBasicAttackDamage(AActor* TargetActor)
{
	AActor* OwnerActor = GetOwner();
	if (!OwnerActor || !OwnerActor->HasAuthority() || BasicAttackDamage <= 0.0f || !DamageEffectClass)
	{
		return false;
	}

	UAbilitySystemComponent* SourceAbilitySystem =
		UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(OwnerActor);
	UAbilitySystemComponent* TargetAbilitySystem =
		UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(TargetActor);
	if (!SourceAbilitySystem || !TargetAbilitySystem)
	{
		return false;
	}
	if (const AMT2CharacterBase* TargetCharacter = Cast<AMT2CharacterBase>(TargetActor);
		TargetCharacter && !TargetCharacter->IsAttackable())
	{
		return false;
	}
	// Authoritative PvP gate: the sweep already filters by hostility, but a click-selected target
	// bypasses it (FindBasicAttackTargets adds it directly), so the hit itself must re-check.
	// Player-vs-player is only hostile inside a duel or with the attacker in aggressive mode.
	if (const AMT2CharacterBase* OwnerCharacter = Cast<AMT2CharacterBase>(OwnerActor);
		OwnerCharacter && !OwnerCharacter->IsHostileTo(TargetActor))
	{
		return false;
	}
	if (AMT2Mob* TargetMob = Cast<AMT2Mob>(TargetActor))
	{
		TargetMob->SetLastDamageInstigator(OwnerActor);
	}
	if (AMT2PlayerCharacter* TargetPlayer = Cast<AMT2PlayerCharacter>(TargetActor))
	{
		TargetPlayer->SetLastPlayerDamageInstigator(Cast<AMT2PlayerCharacter>(OwnerActor));
	}

	// Landing a hit adopts the victim as the selected target when nothing valid is selected, so the
	// ring latches onto whatever you start swinging at (like the old client keeping the last damaged
	// actor). An existing live selection is left alone. Player-controlled attackers only - a mob's
	// swing shouldn't retarget it.
	if (const APawn* OwnerPawn = Cast<APawn>(OwnerActor);
		OwnerPawn && OwnerPawn->IsPlayerControlled() && !HasValidSelectedTarget())
	{
		SetSelectedTarget(TargetActor);
	}

	FGameplayEffectContextHandle EffectContext = SourceAbilitySystem->MakeEffectContext();
	EffectContext.AddSourceObject(this);
	FGameplayEffectSpecHandle DamageSpec =
		SourceAbilitySystem->MakeOutgoingSpec(DamageEffectClass, 1.0f, EffectContext);
	if (!DamageSpec.IsValid())
	{
		return false;
	}

	const AMT2PlayerCharacter* AttackerPlayer = Cast<AMT2PlayerCharacter>(OwnerActor);
	const FResolvedPolymorphCombatState AttackerPolymorph = ResolvePolymorphCombatState(AttackerPlayer);
	const AMT2PlayerCharacter* DefenderPlayer = Cast<AMT2PlayerCharacter>(TargetActor);
	const FResolvedPolymorphCombatState DefenderPolymorph = ResolvePolymorphCombatState(DefenderPlayer);

	// Base (unarmed) hit plus the equipped weapon's rolled attack, mirroring the old game where the
	// weapon's effective physical attack (item_proto Value3/Value4 plus Value5 refinement power,
	// bonuses on equip) adds on top of the character's own attack power. Defense subtracts from the total.
	float AppliedDamage = BasicAttackDamage;
	if (const AMT2CharacterBase* AttackerCharacter = Cast<AMT2CharacterBase>(OwnerActor))
	{
		if (const UMT2CombatStatsComponent* AttackerStats = AttackerCharacter->GetCombatStatsComponent())
		{
			const FMT2CombatStatBonuses& Bonuses = AttackerStats->GetBonuses();
			if (Bonuses.DamageMax > 0.0f)
			{
				AppliedDamage += FMath::FRandRange(Bonuses.DamageMin, Bonuses.DamageMax);
			}
		}
	}
	if (AttackerPolymorph)
	{
		const AMT2PlayerState* State = AttackerPlayer->GetPlayerState<AMT2PlayerState>();
		const int32 Level = State ? State->GetCharacterLevel() : 1;
		// Legacy ComputeBattlePoints sets ATT_GRADE to level*2 + polymorph STR*2. Replace
		// the player's normal stat contribution while retaining item/ball bonuses already in Bonuses.
		AppliedDamage += static_cast<float>(Level * 2 + AttackerPolymorph.PrimaryStats.Strength * 2)
			- BasicAttackDamage;
		if (const UMT2CombatStatsComponent* MobCombat = AttackerPolymorph.MobDefaults->GetCombatStatsComponent())
		{
			const FMT2CombatStats MobStats = MobCombat->GetCalculatedStats();
			const float MobDamage = FMath::FRandRange(MobStats.DamageMin, MobStats.DamageMax);
			AppliedDamage += MobDamage * static_cast<float>(AttackerPolymorph.PowerPercent) * 0.02f;
		}
	}

	// Old CalcAttackRating: DEX and level determine how much of physical attack power survives the
	// attack/evasion comparison. Keep the level contribution outside the multiplier, as the server did.
	if (AttackerPlayer)
	{
		const AMT2PlayerState* AttackerState = AttackerPlayer->GetPlayerState<AMT2PlayerState>();
		const int32 AttackerLevel = AttackerState ? AttackerState->GetCharacterLevel() : 1;
		const int32 AttackerDexterity = AttackerPolymorph
			? AttackerPolymorph.PrimaryStats.Dexterity
			: AttackerPlayer->GetCalculatedPrimaryStats().Dexterity;
		int32 DefenderLevel = 1;
		int32 DefenderDexterity = 0;

		if (DefenderPlayer)
		{
			const AMT2PlayerState* DefenderState = DefenderPlayer->GetPlayerState<AMT2PlayerState>();
			DefenderLevel = DefenderState ? DefenderState->GetCharacterLevel() : 1;
			DefenderDexterity = DefenderPolymorph
				? DefenderPolymorph.PrimaryStats.Dexterity
				: DefenderPlayer->GetCalculatedPrimaryStats().Dexterity;
		}
		else if (const AMT2Mob* DefenderMob = Cast<AMT2Mob>(TargetActor))
		{
			DefenderLevel = DefenderMob->GetMobLevel();
			if (const UMT2PrimaryStatsComponent* DefenderStats = DefenderMob->GetPrimaryStatsComponent())
			{
				DefenderDexterity = DefenderStats->GetCalculatedStats().Dexterity;
			}
		}

		const float LevelAttack = static_cast<float>(AttackerLevel * 2);
		const float AttackRating = MT2PlayerStatFormula::CalculateAttackRating(
			AttackerLevel, AttackerDexterity, DefenderLevel, DefenderDexterity);
		AppliedDamage = (AppliedDamage - LevelAttack) * AttackRating + LevelAttack;
	}
	float TargetDefense = 0.0f;
	if (const AMT2CharacterBase* TargetCharacter = Cast<AMT2CharacterBase>(TargetActor))
	{
		const UMT2CombatStatsComponent* TargetStats = TargetCharacter->GetCombatStatsComponent();
		TargetDefense = TargetStats ? TargetStats->GetCalculatedStats().Defense : 0.0f;
		AppliedDamage = ApplyMarriageToAttack(OwnerActor, TargetActor, AppliedDamage);
		if (DefenderPlayer)
		{
			if (DefenderPolymorph)
			{
				const AMT2PlayerState* State = DefenderPlayer->GetPlayerState<AMT2PlayerState>();
				const int32 Level = State ? State->GetCharacterLevel() : 1;
				const UMT2CombatStatsComponent* MobCombat = DefenderPolymorph.MobDefaults->GetCombatStatsComponent();
				const float MobDefense = MobCombat ? MobCombat->GetCalculatedStats().Defense : 0.0f;
				TargetDefense = static_cast<float>(Level + DefenderPolymorph.PrimaryStats.Constitution) + MobDefense;
			}
			if (!AttackerPlayer)
			{
				TargetDefense += GetMarriageBonus(DefenderPlayer, EMT2MarriageBonus::Defense);
			}
		}
		AppliedDamage = FMath::Max(AppliedDamage - TargetDefense, 1.0f);
	}
	const FResolvedSpecialDamage SpecialDamage = ResolveSpecialDamage(
		Cast<AMT2PlayerCharacter>(OwnerActor), Cast<AMT2PlayerCharacter>(TargetActor),
		AppliedDamage, TargetDefense, false, EMT2DamageDisplayType::Normal);
	const int32 StunChance = AttackerPlayer ? AttackerPlayer->GetItemApplyBonus(EMT2ItemBonusType::StunChance) : 0;
	AppliedDamage = FMath::Max(SpecialDamage.Damage, 1.0f);
	// Old CHARACTER::Damage records the final post-defense damage on the victim's damage map, which
	// is what decides the exp split and drop ownership. It has to happen *before* the effect is
	// applied: an instant lethal hit runs the victim's death (and its reward payout) synchronously
	// inside ApplyGameplayEffectSpecToTarget below, so a hit recorded afterwards would be a hit the
	// killing blow's own reward split never saw.
	if (AMT2Mob* TargetMob = Cast<AMT2Mob>(TargetActor))
	{
		TargetMob->RecordDamage(OwnerActor, AppliedDamage);
	}
	DamageSpec.Data->SetSetByCallerMagnitude(MT2GameplayTags::Data_Damage, AppliedDamage);
	if (const AMT2PlayerCharacter* Attacker = Cast<AMT2PlayerCharacter>(OwnerActor))
	{
		if (const AMT2PlayerCharacter* Victim = Cast<AMT2PlayerCharacter>(TargetActor))
		{
			if (AMT2PlayerState* State = Attacker->GetPlayerState<AMT2PlayerState>())
			{
				State->GetDuelComponent()->RecordHit(Victim->GetPlayerState<AMT2PlayerState>());
			}
		}
	}
	SourceAbilitySystem->ApplyGameplayEffectSpecToTarget(*DamageSpec.Data.Get(), TargetAbilitySystem);
	if (AMT2PlayerCharacter* DamageNumberAttacker = Cast<AMT2PlayerCharacter>(OwnerActor))
	{
		DamageNumberAttacker->ClientShowDamageNumber(
			TargetActor, AppliedDamage, SpecialDamage.DisplayType);
	}
	if (AMT2PlayerCharacter* VictimPlayer = Cast<AMT2PlayerCharacter>(TargetActor))
	{
		VictimPlayer->ClientShowDamageNumber(VictimPlayer, AppliedDamage, SpecialDamage.DisplayType);
	}

	// Instant GameplayEffects resolve synchronously, so by this point a lethal hit has already gone
	// through UMT2HealthComponent::OnDeath -> AMT2Mob::HandleDeath -> PlayMobMotion(FrontDead). Only
	// play a hit-reaction on top of that if the target is still alive, or it would stomp the death motion.
	if (AMT2Mob* TargetMob = Cast<AMT2Mob>(TargetActor); TargetMob && !TargetMob->GetHealthComponent()->IsDead())
	{
		// Matches the old client's ActorInstanceBattle.cpp __HitGood: attacker and victim facing each
		// other (dot product of their forward vectors is negative) is a front hit, otherwise the
		// attacker is roughly behind the victim.
		TargetMob->PlayHitReaction(OwnerActor, PendingHittingType, bPendingSyncPush);

		// Counter-attack: getting hit pulls even a currently-passive mob into combat against its
		// attacker. TickBehavior already knows how to chase and swing once AttackRange (sourced from
		// mob_proto's ATTACK_RANGE) is met - it just needs a target to do it against.
		if (UMT2MobAIComponent* MobAI = TargetMob->GetMobAIComponent())
		{
			MobAI->SetTargetActor(OwnerActor);
		}
	}

	ApplyPendingKnockback(TargetActor);
	// Legacy NormalAttackAffect: only plain attacks stun, and monsters stay stunned twice as long.
	if (AMT2CharacterBase* Victim = Cast<AMT2CharacterBase>(TargetActor))
	{
		Victim->TryStun(StunChance, DefenderPlayer ? 2 : 4);
	}
	OnBasicAttackHit.Broadcast(TargetActor, AppliedDamage);
	return true;
}


void UMT2CombatComponent::ApplyPendingKnockback(AActor* TargetActor)
{
	const float Distance = PendingKnockbackDistance;
	const float Duration = PendingKnockbackDuration;
	const bool bSideways = bPendingKnockbackSideways;
	SetPendingKnockback(0);
	if (Distance <= 0.0f)
	{
		return;
	}
	// Only living victims slide; a corpse keeps its death motion in place.
	if (AMT2CharacterBase* Victim = Cast<AMT2CharacterBase>(TargetActor);
		Victim && !Victim->GetHealthComponent()->IsDead())
	{
		Victim->ApplyKnockback(GetOwner(), Distance, Duration, bSideways);
	}
}

float UMT2CombatComponent::MotionKnockbackDistance(float ExternalForce)
{
	if (!FMath::IsFinite(ExternalForce) || ExternalForce <= 0) { return 0; }
	// Legacy PhysicsObject: mass=1, friction=.3, up to 100 discrete accumulation steps.
	float Distance = 0;
	for (int32 Step = 1; Step <= 100; ++Step)
	{
		const float Velocity = ExternalForce - .3f * Step;
		if (Velocity < .001f) { break; }
		Distance += Velocity;
	}
	return Distance;
}

bool UMT2CombatComponent::ApplySkillDamage(
	AActor* TargetActor, float RawDamage, EMT2DamageDisplayType DisplayType)
{
	AActor* OwnerActor = GetOwner();
	if (!OwnerActor || !OwnerActor->HasAuthority() || RawDamage <= 0.0f || !DamageEffectClass)
	{
		return false;
	}
	if (const AMT2PlayerCharacter* Player = Cast<AMT2PlayerCharacter>(OwnerActor))
	{
		RawDamage *= 1.0f + Player->GetItemApplyBonus(EMT2ItemBonusType::SkillDamage) / 100.0f;
	}

	UAbilitySystemComponent* SourceAbilitySystem =
		UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(OwnerActor);
	UAbilitySystemComponent* TargetAbilitySystem =
		UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(TargetActor);
	if (!SourceAbilitySystem || !TargetAbilitySystem)
	{
		return false;
	}
	if (const AMT2CharacterBase* TargetCharacter = Cast<AMT2CharacterBase>(TargetActor);
		TargetCharacter && !TargetCharacter->IsAttackable())
	{
		return false;
	}
	// Same authoritative PvP gate as basic attacks: skills aimed via the selected target must not
	// damage other players outside a duel / aggressive mode.
	if (const AMT2CharacterBase* OwnerCharacter = Cast<AMT2CharacterBase>(OwnerActor);
		OwnerCharacter && !OwnerCharacter->IsHostileTo(TargetActor))
	{
		return false;
	}
	if (AMT2Mob* TargetMob = Cast<AMT2Mob>(TargetActor))
	{
		TargetMob->SetLastDamageInstigator(OwnerActor);
	}
	if (AMT2PlayerCharacter* TargetPlayer = Cast<AMT2PlayerCharacter>(TargetActor))
	{
		TargetPlayer->SetLastPlayerDamageInstigator(Cast<AMT2PlayerCharacter>(OwnerActor));
	}

	FGameplayEffectContextHandle EffectContext = SourceAbilitySystem->MakeEffectContext();
	EffectContext.AddSourceObject(this);
	FGameplayEffectSpecHandle DamageSpec =
		SourceAbilitySystem->MakeOutgoingSpec(DamageEffectClass, 1.0f, EffectContext);
	if (!DamageSpec.IsValid())
	{
		return false;
	}

	// The skill poly already folds in the attacker's attack power and weapon; only the victim's
	// defense is applied on top, like the old FuncSplashDamage -> Damage() path.
	float AppliedDamage = RawDamage;
	float TargetDefense = 0.0f;
	if (const AMT2CharacterBase* TargetCharacter = Cast<AMT2CharacterBase>(TargetActor))
	{
		const UMT2CombatStatsComponent* TargetStats = TargetCharacter->GetCombatStatsComponent();
		TargetDefense = TargetStats ? TargetStats->GetCalculatedStats().Defense : 0.0f;
		AppliedDamage = FMath::Max(
			ApplyMarriageToAttack(OwnerActor, TargetActor, AppliedDamage) - TargetDefense, 1.0f);
	}
	const FResolvedSpecialDamage SpecialDamage = ResolveSpecialDamage(
		Cast<AMT2PlayerCharacter>(OwnerActor), Cast<AMT2PlayerCharacter>(TargetActor),
		AppliedDamage, TargetDefense, true, DisplayType);
	AppliedDamage = FMath::Max(SpecialDamage.Damage, 1.0f);
	// Old CHARACTER::Damage records the final post-defense damage on the victim's damage map, which
	// is what decides the exp split and drop ownership. It has to happen *before* the effect is
	// applied: an instant lethal hit runs the victim's death (and its reward payout) synchronously
	// inside ApplyGameplayEffectSpecToTarget below, so a hit recorded afterwards would be a hit the
	// killing blow's own reward split never saw.
	if (AMT2Mob* TargetMob = Cast<AMT2Mob>(TargetActor))
	{
		TargetMob->RecordDamage(OwnerActor, AppliedDamage);
	}
	DamageSpec.Data->SetSetByCallerMagnitude(MT2GameplayTags::Data_Damage, AppliedDamage);
	if (const AMT2PlayerCharacter* Attacker = Cast<AMT2PlayerCharacter>(OwnerActor))
	{
		if (const AMT2PlayerCharacter* Victim = Cast<AMT2PlayerCharacter>(TargetActor))
		{
			if (AMT2PlayerState* State = Attacker->GetPlayerState<AMT2PlayerState>())
			{
				State->GetDuelComponent()->RecordHit(Victim->GetPlayerState<AMT2PlayerState>());
			}
		}
	}
	SourceAbilitySystem->ApplyGameplayEffectSpecToTarget(*DamageSpec.Data.Get(), TargetAbilitySystem);
	if (AMT2PlayerCharacter* AttackerPlayer = Cast<AMT2PlayerCharacter>(OwnerActor))
	{
		AttackerPlayer->ClientShowDamageNumber(TargetActor, AppliedDamage, SpecialDamage.DisplayType);
	}
	if (AMT2PlayerCharacter* VictimPlayer = Cast<AMT2PlayerCharacter>(TargetActor))
	{
		VictimPlayer->ClientShowDamageNumber(VictimPlayer, AppliedDamage, SpecialDamage.DisplayType);
	}

	if (AMT2Mob* TargetMob = Cast<AMT2Mob>(TargetActor); TargetMob && !TargetMob->GetHealthComponent()->IsDead())
	{
		TargetMob->PlayHitReaction(OwnerActor, PendingHittingType, bPendingSyncPush);
		if (UMT2MobAIComponent* MobAI = TargetMob->GetMobAIComponent())
		{
			MobAI->SetTargetActor(OwnerActor);
		}
	}

	ApplyPendingKnockback(TargetActor);
	OnBasicAttackHit.Broadcast(TargetActor, AppliedDamage);
	return true;
}

void UMT2CombatComponent::StartBasicAttackLoop()
{
	if (bBasicAttackHeld || !GetWorld())
	{
		return;
	}

	bBasicAttackHeld = true;
	GetWorld()->GetTimerManager().ClearTimer(BasicAttackTimer);
	// Clicking or tapping again while the last strike runs carries its combo on, as holding does.
	constexpr double ComboGraceSeconds = 0.25;
	const bool bStriking = CurrentComboIndex != INDEX_NONE &&
		GetWorld()->GetTimeSeconds() <= LastAttackTime + CurrentAttackInputWindow + ComboGraceSeconds;
	if (!bStriking)
	{
		ResetBasicAttackCombo();
		if (GetOwner() && !GetOwner()->HasAuthority())
		{
			ServerResetBasicAttackCombo();
		}
	}
	RequestBasicAttack();
	// A valid attack motion schedules its own .msa DirectInputTime in NotifyAttackMotion. Keep a
	// fallback only for an unavailable animation/ability so holding attack never stalls permanently.
	if (!GetWorld()->GetTimerManager().IsTimerActive(BasicAttackTimer))
	{
		ScheduleNextBasicAttack(BasicAttackInterval);
	}
}

void UMT2CombatComponent::NotifyAttackMotion(float InputWindowSeconds, const FVector& WorldAdvance)
{
	if (InputWindowSeconds <= 0.0f)
	{
		return;
	}
	CurrentAttackInputWindow = FMath::Max(InputWindowSeconds, 0.05f);
	CurrentAttackWorldAdvance = WorldAdvance;
	if (!bBasicAttackHeld || !GetWorld()) return;

	ScheduleNextBasicAttack(CurrentAttackInputWindow);
}

void UMT2CombatComponent::StopBasicAttackLoop()
{
	bBasicAttackHeld = false;
	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(BasicAttackTimer);
	}
}

void UMT2CombatComponent::RequestBasicAttack()
{
	if (!bBasicAttackHeld)
	{
		return;
	}
	// Consume the one-shot before activation, so a new animation timer can be distinguished
	// from the callback currently executing. Interrupted/missing motion must not strand held input.
	GetWorld()->GetTimerManager().ClearTimer(BasicAttackTimer);

	bool bActivated = false;
	if (UAbilitySystemComponent* AbilitySystem =
		UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner()))
	{
		FGameplayTagContainer AttackTags;
		AttackTags.AddTag(MT2GameplayTags::Ability_Attack);
		bActivated = AbilitySystem->TryActivateAbilitiesByTag(AttackTags, true);
	}
	if (bBasicAttackHeld && !GetWorld()->GetTimerManager().IsTimerActive(BasicAttackTimer))
	{
		ScheduleNextBasicAttack(bActivated ? BasicAttackInterval : BasicAttackRetryInterval);
	}
}

void UMT2CombatComponent::ScheduleNextBasicAttack(float DelaySeconds)
{
	if (!bBasicAttackHeld || !GetWorld())
	{
		return;
	}
	GetWorld()->GetTimerManager().SetTimer(
		BasicAttackTimer, this, &UMT2CombatComponent::RequestBasicAttack,
		FMath::Max(DelaySeconds, 0.01f), false);
}

void UMT2CombatComponent::ResetBasicAttackCombo()
{
	CurrentComboIndex = INDEX_NONE;
	LastAttackTime = -DBL_MAX;
}

int32 UMT2CombatComponent::AdvanceBasicAttackCombo()
{
	if (CurrentComboIndex == INDEX_NONE)
	{
		return 0;
	}
	const int32 ComboLength = FMath::Max(BasicAttackComboLength, 1);
	const int32 NextIndex = CurrentComboIndex + 1;
	return NextIndex < ComboLength
		? NextIndex
		: FMath::Clamp(BasicAttackComboLoopStartIndex, 0, ComboLength - 1);
}

void UMT2CombatComponent::ServerResetBasicAttackCombo_Implementation()
{
	ResetBasicAttackCombo();
}

void UMT2CombatComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	// Only the owning client draws the ring / reads its own selection, so it doesn't need to go to
	// everyone.
	DOREPLIFETIME_CONDITION(UMT2CombatComponent, SelectedTarget, COND_OwnerOnly);
}

namespace
{
	bool IsInvisible(const AActor* Actor)
	{
		const auto* Character = Cast<AMT2CharacterBase>(Actor);
		return Character && Character->IsInvisible();
	}
}

void UMT2CombatComponent::SetSelectedTarget(AActor* NewTarget)
{
	if (IsInvisible(NewTarget)) { NewTarget = nullptr; }
	// Set the value locally on both the server (authoritative) and the owning client (optimistic).
	// The optimistic client set matters: client-side readers - notably UpdateCombatEngagement's Tick
	// - call GetSelectedTarget() the very next frame, and without a local value they'd see the not-
	// yet-replicated null and immediately treat the fresh click as "target gone" and clear it. When
	// the server's value replicates back it just reconfirms the same target (or corrects a reject).
	// Simulated proxies never call this, so writing the replicated property here is safe.
	SelectedTarget = NewTarget;
	BroadcastTargetIfChanged(NewTarget);

	// Every server-side consumer - skill targeting, the attack sweep, the range checks - reads the
	// selection there, so a client's pick must reach the server or the player looks untargeted.
	if (GetOwnerRole() == ROLE_AutonomousProxy)
	{
		ServerSetSelectedTarget(NewTarget);
	}
}

void UMT2CombatComponent::ServerSetSelectedTarget_Implementation(AActor* NewTarget)
{
	if (IsInvisible(NewTarget)) { NewTarget = nullptr; }
	// The selection is only intent: hostility, range and liveness are still validated server-side
	// wherever the target is actually used.
	SelectedTarget = NewTarget;
	BroadcastTargetIfChanged(NewTarget);
}

void UMT2CombatComponent::OnRep_SelectedTarget()
{
	BroadcastTargetIfChanged(SelectedTarget);
}

void UMT2CombatComponent::BroadcastTargetIfChanged(AActor* NewTarget)
{
	AActor* OldTarget = LastBroadcastTarget.Get();
	if (OldTarget == NewTarget)
	{
		return;
	}
	LastBroadcastTarget = NewTarget;
	OnSelectedTargetChanged.Broadcast(OldTarget, NewTarget);
}

bool UMT2CombatComponent::HasValidSelectedTarget() const
{
	const AActor* Target = SelectedTarget;
	if (!Target)
	{
		return false;
	}
	const AMT2CharacterBase* Character = Cast<AMT2CharacterBase>(Target);
	if (Character && !Character->IsAttackable())
	{
		return false;
	}
	const UAbilitySystemComponent* AbilitySystem =
		UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Target);
	return AbilitySystem && !AbilitySystem->HasMatchingGameplayTag(MT2GameplayTags::Status_Dead);
}

AActor* UMT2CombatComponent::FindFrontTarget(float MaxDistance) const
{
	const AMT2CharacterBase* OwnerCharacter = Cast<AMT2CharacterBase>(GetOwner());
	if (!OwnerCharacter || MaxDistance <= 0.0f)
	{
		return nullptr;
	}
	// Old NEW_GetFrontInstance constants.
	const UMT2GameplaySettings& Settings = UMT2GameplaySettings::Get();
	const float HalfFanMinAngle = FMath::Min(
		Settings.CombatFanMinimumAngleDegrees, Settings.CombatFanMaximumAngleDegrees);
	const float HalfFanMaxAngle = FMath::Max(
		Settings.CombatFanMinimumAngleDegrees, Settings.CombatFanMaximumAngleDegrees);
	const float FanMaximumDistance = FMath::Max(Settings.CombatFanMaximumAngleDistance, 0.0f);
	const float RotPerUnit = FanMaximumDistance > UE_SMALL_NUMBER
		? (HalfFanMaxAngle - HalfFanMinAngle) / FanMaximumDistance
		: 0.0f;

	// Every hostile in range is a candidate; the fan then rejects the ones off to the side.
	const TArray<AActor*> Candidates = FindSplashTargets(
		OwnerCharacter->GetActorLocation(), MaxDistance, 0);
	const float OwnerYaw = OwnerCharacter->GetActorRotation().Yaw;

	for (AActor* Candidate : Candidates)
	{
		if (IsInvisible(Candidate)) { continue; }
		const FVector ToCandidate = Candidate->GetActorLocation() - OwnerCharacter->GetActorLocation();
		const float Distance = FMath::Min(ToCandidate.Size2D(), FanMaximumDistance);
		const float HalfFanRot = (HalfFanMaxAngle - HalfFanMinAngle)
			- RotPerUnit * Distance + HalfFanMinAngle;
		const float DeltaYaw = FMath::Abs(
			FMath::FindDeltaAngleDegrees(OwnerYaw, ToCandidate.Rotation().Yaw));
		if (DeltaYaw <= HalfFanRot)
		{
			// FindSplashTargets already sorted by distance, so the first hit is the nearest.
			return Candidate;
		}
	}
	return nullptr;
}

TArray<AActor*> UMT2CombatComponent::FindSplashTargets(
	const FVector& Center, float Radius, int32 MaxHits) const
{
	TArray<AActor*> Targets;
	const AMT2CharacterBase* OwnerCharacter = Cast<AMT2CharacterBase>(GetOwner());
	UWorld* World = GetWorld();
	if (!OwnerCharacter || !World || Radius <= 0.0f)
	{
		return Targets;
	}

	FCollisionObjectQueryParams ObjectQuery;
	ObjectQuery.AddObjectTypesToQuery(ECC_Pawn);
	// Mobs live on their own object channel, not Pawn (see AMT2Mob's constructor).
	ObjectQuery.AddObjectTypesToQuery(ECC_GameTraceChannel1);
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(MT2SkillSplash), false, GetOwner());

	TArray<FOverlapResult> Overlaps;
	World->OverlapMultiByObjectType(
		Overlaps, Center, FQuat::Identity, ObjectQuery, FCollisionShape::MakeSphere(Radius), QueryParams);

	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Candidate = Overlap.GetActor();
		if (!Candidate || Targets.Contains(Candidate) || !OwnerCharacter->IsHostileTo(Candidate))
		{
			continue;
		}
		const UAbilitySystemComponent* CandidateAbilitySystem =
			UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Candidate);
		if (!CandidateAbilitySystem
			|| CandidateAbilitySystem->HasMatchingGameplayTag(MT2GameplayTags::Status_Dead))
		{
			continue;
		}
		Targets.Add(Candidate);
	}

	// The old cap keeps whoever the sectree walk reached first; nearest-first is the fair reading.
	Targets.Sort([&Center](const AActor& A, const AActor& B)
	{
		return FVector::DistSquared(Center, A.GetActorLocation())
			< FVector::DistSquared(Center, B.GetActorLocation());
	});
	if (MaxHits > 0 && Targets.Num() > MaxHits)
	{
		Targets.SetNum(MaxHits);
	}
	return Targets;
}

TArray<AActor*> UMT2CombatComponent::FindBasicAttackTargets() const
{
	TArray<AActor*> Targets;
	const AActor* OwnerActor = GetOwner();
	UWorld* World = GetWorld();
	if (!OwnerActor || !World)
	{
		return Targets;
	}

	// A click-selected target is always hit if it is in range, even when the sweep misses it -
	// otherwise clicking a specific mob wouldn't reliably mean attacking THAT mob. It goes in first
	// so it stays the "primary" victim the callers report.
	if (AActor* Target = SelectedTarget)
	{
		const UAbilitySystemComponent* TargetAbilitySystem = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Target);
		const bool bTargetAlive = TargetAbilitySystem && !TargetAbilitySystem->HasMatchingGameplayTag(MT2GameplayTags::Status_Dead);
		const bool bInRange = FVector::DistSquared(OwnerActor->GetActorLocation(), Target->GetActorLocation()) <= FMath::Square(BasicAttackRange);
		const AMT2CharacterBase* TargetCharacter = Cast<AMT2CharacterBase>(Target);
		if (bTargetAlive && bInRange && (!TargetCharacter || TargetCharacter->IsAttackable()))
		{
			Targets.Add(Target);
		}
	}

	// The swing covers a vertical band spanning the attacker's own body height, extending forward to
	// BasicAttackRange and BasicAttackRadius to either side. It is gathered with an *overlap*, not a
	// sweep: a sweep stops at the first blocking hit, so in a crowd the nearest mob shielded everyone
	// behind it and a swing into a pack only landed on one or two. Nothing about a body should stop a
	// blade from reaching the mob behind it, so every hostile standing in the volume is a victim.
	const float AttackerHalfHeight = GetTraceHeight(OwnerActor);
	const FVector Start = OwnerActor->GetActorLocation();
	const FVector Forward = OwnerActor->GetActorForwardVector().GetSafeNormal2D();
	const FVector End = Start + Forward * BasicAttackRange;

	FCollisionObjectQueryParams ObjectQuery;
	ObjectQuery.AddObjectTypesToQuery(ECC_Pawn);
	// Mobs use the "Mob" collision profile/object type (see AMT2Mob's constructor), not Pawn, so
	// they need to be queried for separately or basic attacks would never find them.
	ObjectQuery.AddObjectTypesToQuery(ECC_GameTraceChannel1);

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(MT2BasicAttack), false, OwnerActor);
	TArray<FOverlapResult> Overlaps;
	// One capsule wide enough to contain the whole swing; candidates are then narrowed to the actual
	// swept volume below, which the overlap shape only approximates.
	World->OverlapMultiByObjectType(
		Overlaps,
		(Start + End) * 0.5f,
		FQuat::Identity,
		ObjectQuery,
		FCollisionShape::MakeCapsule(BasicAttackRange * 0.5f + BasicAttackRadius, AttackerHalfHeight),
		QueryParams);

	TSet<TObjectPtr<AActor>> CheckedActors;
	for (AActor* AlreadyTargeted : Targets)
	{
		CheckedActors.Add(AlreadyTargeted);
	}
	TArray<AActor*> SweptTargets;
	TArray<FHitResult> GeometryHits;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Candidate = Overlap.GetActor();
		if (!Candidate || Candidate == OwnerActor || CheckedActors.Contains(Candidate))
		{
			continue;
		}
		CheckedActors.Add(Candidate);

		UAbilitySystemComponent* CandidateAbilitySystem =
			UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Candidate);
		if (!CandidateAbilitySystem || CandidateAbilitySystem->HasMatchingGameplayTag(MT2GameplayTags::Status_Dead))
		{
			continue;
		}
		// Old battle_is_attackable: a swing only lands on the other side. Without this, an attack
		// sweeping several actors would hit the attacker's own faction and NPCs too.
		const AMT2CharacterBase* OwnerCharacter = Cast<AMT2CharacterBase>(OwnerActor);
		if (!OwnerCharacter || !OwnerCharacter->IsHostileTo(Candidate))
		{
			continue;
		}

		// Narrow the round overlap down to the swing itself: how far the target stands from the line
		// the weapon travels, measured on the ground plane and allowing for the target's own width.
		const FVector CandidateLocation = Candidate->GetActorLocation();
		const float DistanceToSwing = FMath::PointDistToSegment(
			FVector(CandidateLocation.X, CandidateLocation.Y, 0.0f),
			FVector(Start.X, Start.Y, 0.0f),
			FVector(End.X, End.Y, 0.0f));
		if (DistanceToSwing > BasicAttackRadius + GetTraceRadius(Candidate))
		{
			continue;
		}

		// Line of sight, against level geometry only. Tracing on Visibility would let another mob's
		// body count as cover, which is the crowd-blocking problem again by a different route.
		FCollisionObjectQueryParams GeometryQuery;
		GeometryQuery.AddObjectTypesToQuery(ECC_WorldStatic);
		GeometryQuery.AddObjectTypesToQuery(ECC_WorldDynamic);
		// Actor locations are already capsule centers. Object traces ignore channel responses,
		// so an enclosing overlap-only room/trigger must not count as a solid wall.
		GeometryHits.Reset();
		World->LineTraceMultiByObjectType(GeometryHits, Start, CandidateLocation, GeometryQuery, QueryParams);
		const bool bBlocked = GeometryHits.ContainsByPredicate([](const FHitResult& Hit)
		{
			const UPrimitiveComponent* Component = Hit.GetComponent();
			return Component && Component->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Block;
		});
		if (bBlocked)
		{
			continue;
		}
		SweptTargets.Add(Candidate);
	}

	// Nearest first, so the closest victim is the one callers treat as the primary target.
	SweptTargets.Sort([OwnerActor](const AActor& A, const AActor& B)
	{
		return FVector::DistSquared(OwnerActor->GetActorLocation(), A.GetActorLocation())
			< FVector::DistSquared(OwnerActor->GetActorLocation(), B.GetActorLocation());
	});
	Targets.Append(SweptTargets);
	return Targets;
}
