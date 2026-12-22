/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "Items/Use/MT2ResourceRefillItemTemplate.h"
#include "Characters/MT2PlayerCharacter.h"
#include "Components/MT2HealthComponent.h"
#include "Components/MT2ManaComponent.h"
#include "Components/MT2StaminaComponent.h"
#include "Components/MT2StatusEffectComponent.h"

EMT2ItemUseExecution UMT2ResourceRefillItemTemplate::ExecuteUse(
	AMT2PlayerCharacter& Character, UMT2InventoryComponent& Inventory, int32 InventorySlot) const
{
	const auto* Effects = Character.GetStatusEffectComponent();
	UMT2ResourceComponent* Target = Resource == EMT2RefillResource::Health
		? static_cast<UMT2ResourceComponent*>(Character.GetHealthComponent())
		: Resource == EMT2RefillResource::Mana
		? static_cast<UMT2ResourceComponent*>(Character.GetManaComponent())
		: static_cast<UMT2ResourceComponent*>(Character.GetStaminaComponent());
	if (!Character.HasAuthority() || !Character.GetHealthComponent() || Character.GetHealthComponent()->IsDead() ||
		!Target || !Target->IsInitialized() || (Effects && Effects->HasEffectFlag(EMT2EffectFlag::Stun)))
		return EMT2ItemUseExecution::Rejected;
	if (Target->GetCurrentValue() < Target->GetMaxValue())
	{
		switch (Resource)
		{
		case EMT2RefillResource::Health: Character.GetHealthComponent()->SetHealth(Target->GetMaxValue()); break;
		case EMT2RefillResource::Mana: Character.GetManaComponent()->SetMana(Target->GetMaxValue()); break;
		case EMT2RefillResource::Stamina: Character.GetStaminaComponent()->SetStamina(Target->GetMaxValue()); break;
		}
	}
	return EMT2ItemUseExecution::Consume;
}
