/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "Items/Use/MT2TimedEffectItemTemplate.h"
#include "Characters/MT2PlayerCharacter.h"
#include "Components/MT2StatusEffectComponent.h"
#include "Particles/ParticleSystem.h"
#include "Sound/SoundBase.h"

EMT2ItemUseExecution UMT2TimedEffectItemTemplate::ExecuteUse(
	AMT2PlayerCharacter& Character, UMT2InventoryComponent& Inventory, int32 InventorySlot) const
{
	UMT2StatusEffectComponent* Effects = Character.GetStatusEffectComponent();
	if (!Character.HasAuthority() || !Effects || EffectIdentity.ToLegacyId() <= 0 || DurationSeconds <= 0)
	{
		return EMT2ItemUseExecution::Rejected;
	}
	FMT2StatusEffect Effect;
	Effect.Type = EffectIdentity;
	Effect.SourceItemVnum = Vnum;
	Effect.ApplyType = BonusType;
	Effect.ApplyValue = BonusValue;
	Effect.Flags = EffectFlag == EMT2EffectFlag::None ? 0 : static_cast<int32>(1u << static_cast<uint8>(EffectFlag));
	Effect.RemainingSeconds = DurationSeconds;
	Effect.bRemoveOnDeath = true; // Legacy keeps only affects 500-599 through death.
	Effect.Icon = Icon;
	if (!Effects->AddEffect(Effect))
	{
		return EMT2ItemUseExecution::Rejected;
	}
	if (!UseEffect.IsNull() || !UseSound.IsNull())
	{
		Character.MulticastPlayItemVisual(GetClass(), 0, Character.GetActorLocation());
	}
	return EMT2ItemUseExecution::Consume;
}

void UMT2TimedEffectItemTemplate::PlayUseVisual(
	AMT2PlayerCharacter& Character, int32 Variant, const FVector& Location) const
{
	PlayGroundVisual(Character, UseEffect, UseSound, 0.0f);
}
