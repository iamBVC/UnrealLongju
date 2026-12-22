/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once
#include "Items/Templates/MT2ItemUseTemplate.h"

#include "Items/MT2ItemTemplate.h"
#include "MT2ItemActionTemplate.generated.h"

class AMT2PlayerCharacter;
class UMT2InventoryComponent;
class UParticleSystem;
class USoundBase;

// Server-only behavior hook for special right-click items. Accepted starts an asynchronous action
// (usually a dialog); Consume completes immediately and lets the inventory remove one item.
UCLASS(Abstract, Blueprintable)
class METIN2_API UMT2ItemActionTemplate : public UMT2ItemUseTemplate
{
	GENERATED_BODY()

public:
	// Native behavior may precede legacy quest dispatch when that quest only contains an incomplete
	// imported compatibility script. Most action items keep quest-first behavior.
	virtual bool ExecuteBeforeQuestItemUse() const { return false; }

	virtual EMT2ItemUseExecution ExecuteUse(
		AMT2PlayerCharacter& Character, UMT2InventoryComponent& Inventory,
		int32 InventorySlot) const override PURE_VIRTUAL(
			UMT2ItemActionTemplate::ExecuteUse, return EMT2ItemUseExecution::Rejected;);

	// Client-side show for AMT2PlayerCharacter::MulticastPlayItemVisual / ClientPlayItemVisual. The
	// server chooses Variant and Location; their meaning belongs to the item.
	virtual void PlayUseVisual(AMT2PlayerCharacter& Character, int32 Variant, const FVector& Location) const {}

protected:
	// One-shot effect and sound at the character's feet.
	static void PlayGroundVisual(const AMT2PlayerCharacter& Character, const TSoftObjectPtr<UParticleSystem>& Effect,
		const TSoftObjectPtr<USoundBase>& Sound, float Yaw);
};
