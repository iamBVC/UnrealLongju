/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once
#include "Components/MT2AffectTypes.h"
#include "Items/Types/MT2ItemBonusTypes.h"
#include "Items/Use/MT2ItemActionTemplate.h"
#include "MT2TimedEffectItemTemplate.generated.h"

class UParticleSystem;
class USoundBase;

// Spends one item for one timed effect; using another restarts the timer.
// Legacy firecracker 50107 and spinning top 50108 (+30% stun chance), fish mind pill 27610.
UCLASS(Blueprintable)
class METIN2_API UMT2TimedEffectItemTemplate : public UMT2ItemActionTemplate
{
	GENERATED_BODY()

public:
	virtual EMT2ItemUseExecution ExecuteUse(
		AMT2PlayerCharacter& Character, UMT2InventoryComponent& Inventory,
		int32 InventorySlot) const override;
	virtual void PlayUseVisual(AMT2PlayerCharacter& Character, int32 Variant, const FVector& Location) const override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Effect")
	FMT2AffectIdentifier EffectIdentity;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Effect")
	EMT2EffectFlag EffectFlag = EMT2EffectFlag::None;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Effect")
	EMT2ItemBonusType BonusType = EMT2ItemBonusType::None;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Effect")
	int32 BonusValue = 0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Effect", meta = (ClampMin = "1", Units = "s"))
	int32 DurationSeconds = 0;

	// Shown and heard where the item was used, by everyone nearby. Optional.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Effect")
	TSoftObjectPtr<UParticleSystem> UseEffect;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Effect")
	TSoftObjectPtr<USoundBase> UseSound;
};
