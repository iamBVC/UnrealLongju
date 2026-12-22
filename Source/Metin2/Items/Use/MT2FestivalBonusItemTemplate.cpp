/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "Items/Use/MT2FestivalBonusItemTemplate.h"
#include "Characters/MT2PlayerCharacter.h"
#include "Components/MT2StatusEffectComponent.h"
#include "Items/MT2InventoryComponent.h"
#include "Player/MT2PlayerController.h"

EMT2ItemUseExecution UMT2FestivalBonusItemTemplate::ExecuteUse(
	AMT2PlayerCharacter& Character, UMT2InventoryComponent& Inventory, int32 InventorySlot) const
{
	UMT2StatusEffectComponent* Effects = Character.GetStatusEffectComponent();
	if (!Character.HasAuthority() || !Effects || EffectIdentity.ToLegacyId() <= 0 || DurationSeconds <= 0 ||
		MovementSpeed + AttackPercent + ExperiencePercent <= 0)
	{
		return EMT2ItemUseExecution::Rejected;
	}
	if (bRejectWhileActive && Effects->HasEffectType(EffectIdentity))
	{
		if (AMT2PlayerController* Controller = Cast<AMT2PlayerController>(Character.GetController()))
		{
			Controller->SendSystemChatMessage(
				NSLOCTEXT("MT2FestivalBonus", "Active", "This effect is already active.").ToString());
		}
		return EMT2ItemUseExecution::Rejected;
	}
	Effects->RemoveEffectsByType(EffectIdentity);
	const TPair<EMT2ItemBonusType, int32> Bonuses[] = {
		{EMT2ItemBonusType::MovementSpeed, MovementSpeed},
		{EMT2ItemBonusType::MallAttackBonus, AttackPercent},
		{EMT2ItemBonusType::MallExperienceBonus, ExperiencePercent}};
	for (const TPair<EMT2ItemBonusType, int32>& Bonus : Bonuses)
	{
		if (Bonus.Value <= 0)
		{
			continue;
		}
		FMT2StatusEffect Effect;
		Effect.Type = EffectIdentity;
		Effect.SourceItemVnum = Vnum;
		Effect.ApplyType = Bonus.Key;
		Effect.ApplyValue = Bonus.Value;
		Effect.RemainingSeconds = DurationSeconds;
		Effect.bRemoveOnDeath = true; // Legacy keeps only affects 500-599 through death.
		Effect.Icon = Icon;
		if (Bonus.Key == EMT2ItemBonusType::MovementSpeed)
		{
			Effect.Flags = 1u << static_cast<uint8>(EMT2EffectFlag::MoveSpeedPotion);
		}
		Effects->AddEffect(Effect, false);
	}
	return EMT2ItemUseExecution::Consume;
}
