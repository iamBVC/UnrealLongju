/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "Items/Use/MT2PolymorphRemovalItemTemplate.h"
#include "Characters/MT2PlayerCharacter.h"
#include "Combat/MT2CombatComponent.h"
#include "Components/MT2StatusEffectComponent.h"

EMT2ItemUseExecution UMT2PolymorphRemovalItemTemplate::ExecuteUse(
	AMT2PlayerCharacter& Character, UMT2InventoryComponent& Inventory, int32 InventorySlot) const
{
	if (!Character.HasAuthority()) return EMT2ItemUseExecution::Rejected;
	const auto* Combat = Character.GetCombatComponent();
	AActor* Selected = Combat ? Combat->GetSelectedTarget() : nullptr;
	// A selected non-character never falls back to the user.
	auto* Target = Selected ? Cast<AMT2CharacterBase>(Selected) : &Character;
	auto* Effects = Target ? Target->GetStatusEffectComponent() : nullptr;
	return Effects && Effects->RemoveEffectsByType(FMT2AffectIdentifier::FromBuiltin(EMT2BuiltinAffect::Polymorph)) > 0
		? EMT2ItemUseExecution::Accepted : EMT2ItemUseExecution::Rejected;
}
