/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once
#include "Components/MT2AffectTypes.h"
#include "Items/Use/MT2ItemActionTemplate.h"
#include "MT2FestivalBonusItemTemplate.generated.h"

// Legacy Ramadan candy (50183) and Nog pouch (50216): one timed effect with three bonuses.
UCLASS(Blueprintable)
class METIN2_API UMT2FestivalBonusItemTemplate : public UMT2ItemActionTemplate
{
	GENERATED_BODY()

public:
	virtual EMT2ItemUseExecution ExecuteUse(
		AMT2PlayerCharacter& Character, UMT2InventoryComponent& Inventory,
		int32 InventorySlot) const override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bonus")
	FMT2AffectIdentifier EffectIdentity;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bonus", meta = (ClampMin = "0"))
	int32 MovementSpeed = 0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bonus", meta = (ClampMin = "0", Units = "Percent"))
	int32 AttackPercent = 0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bonus", meta = (ClampMin = "0", Units = "Percent"))
	int32 ExperiencePercent = 0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bonus", meta = (ClampMin = "1", Units = "s"))
	int32 DurationSeconds = 0;

	// Off: using another one restarts the timer. On: it is refused until the effect ends.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bonus")
	bool bRejectWhileActive = false;
};
