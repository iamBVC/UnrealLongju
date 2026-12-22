/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once
#include "Items/Templates/MT2ItemEquipmentTemplate.h"
#include "MT2ItemUniqueTemplate.generated.h"

class UParticleSystem;

UCLASS(Blueprintable)
class METIN2_API UMT2ItemUniqueTemplate : public UMT2ItemEquipmentTemplate
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Unique")
	FMT2ItemUniqueSubtypeSelection UniqueSubType;

	// Two items of the same group cannot be worn together. None: only identical items are of the same kind.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Unique|Effects")
	FName EffectGroup;

	// Extra experience for the wearer, multiplied with every other bonus.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Unique|Effects", meta = (ClampMin = "0", Units = "Percent"))
	int32 ExperiencePercent = 0;

	// Extra experience for the whole party while its leader wears the item.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Unique|Effects", meta = (ClampMin = "0", Units = "Percent"))
	int32 PartyExperiencePercent = 0;

	// Extra chance for every item in the loot table of a killed monster.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Unique|Effects", meta = (ClampMin = "0", Units = "Percent"))
	int32 ItemDropPercent = 0;

	// Extra Yang from monsters. King monsters are excluded: in the original they always drop it.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Unique|Effects", meta = (ClampMin = "0", Units = "Percent"))
	int32 YangPercent = 0;

	// Faster recovery from negative karma, by killing monsters and by playing time.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Unique|Effects", meta = (ClampMin = "0", Units = "Percent"))
	int32 KarmaKillRecoveryPercent = 0;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Unique|Effects", meta = (ClampMin = "0", Units = "Percent"))
	int32 KarmaTimeRecoveryPercent = 0;

	// Better catches, and the fish is named as soon as it bites.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Unique|Effects")
	bool bImprovesFishing = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Unique|Effects")
	bool bHidesKarmaTitle = false;

	// Dropped in place of other equipment when the wearer would lose some.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Unique|Effects")
	bool bLostInsteadOfEquipment = false;

	// Shown once around the wearer when the item is put on.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Unique|Effects")
	TSoftObjectPtr<UParticleSystem> EquipEffect;

	bool IsSameKind(const UMT2ItemUniqueTemplate& Other) const
	{
		return &Other == this || (!EffectGroup.IsNone() && EffectGroup == Other.EffectGroup);
	}
};
