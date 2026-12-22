/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "Items/Use/MT2WhiteFlagItemTemplate.h"
#include "Characters/MT2PlayerCharacter.h"
#include "Components/MT2StatusEffectComponent.h"
#include "Engine/World.h"
#include "World/MT2WorldSimulationSubsystem.h"

EMT2ItemUseExecution UMT2WhiteFlagItemTemplate::ExecuteUse(
	AMT2PlayerCharacter& Character, UMT2InventoryComponent& Inventory, int32 InventorySlot) const
{
	UMT2StatusEffectComponent* Effects = Character.GetStatusEffectComponent();
	if (!Character.HasAuthority() || !Character.GetWorld() || !Effects || DurationSeconds <= 0)
	{
		return EMT2ItemUseExecution::Rejected;
	}
	FMT2StatusEffect Effect;
	Effect.Type = FMT2AffectIdentifier::FromBuiltin(EMT2BuiltinAffect::ReviveInvisible);
	Effect.SourceItemVnum = Vnum;
	Effect.Flags = 1 << static_cast<uint8>(EMT2EffectFlag::ReviveInvisible);
	Effect.RemainingSeconds = DurationSeconds;
	Effect.bRemoveOnDeath = true;
	Effect.Icon = Icon;
	if (!Effects->AddEffect(Effect))
	{
		return EMT2ItemUseExecution::Rejected;
	}
	if (UMT2WorldSimulationSubsystem* Simulation = Character.GetWorld()->GetSubsystem<UMT2WorldSimulationSubsystem>())
	{
		Simulation->ClearMobTargetsFor(&Character);
	}
	return EMT2ItemUseExecution::Consume;
}
