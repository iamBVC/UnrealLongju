/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once
#include "Items/Templates/MT2ItemEquipmentTemplate.h"
#include "Marriage/MT2MarriageTypes.h"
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

	// Couple jewels: only married players can wear them, and either spouse gives the bonus to both.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Unique|Marriage")
	EMT2MarriageBonus MarriageBonus = EMT2MarriageBonus::None;

	// Value for love points below 65, 80 and 100 percent, and for 100 percent.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Unique|Marriage")
	TArray<int32> MarriageBonusByGrade;

	// Lovebird Feathers: love grows faster while either spouse wears one.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Unique|Marriage")
	bool bLovebirdFeather = false;

	// Emotion Masks: the wearer can clap, dance, kiss...
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Unique|Effects")
	bool bAllowsEmotions = false;

	// Language Rings: the wearer understands the other kingdoms and is understood by them.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Unique|Effects")
	bool bUnderstandsEveryLanguage = false;

	// Storage Chests: the storeroom opens with three pages instead of one.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Unique|Effects")
	bool bEnlargesStorage = false;

	// Shown once around the wearer when the item is put on.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Unique|Effects")
	TSoftObjectPtr<UParticleSystem> EquipEffect;

	bool IsSameKind(const UMT2ItemUniqueTemplate& Other) const
	{
		return &Other == this || (!EffectGroup.IsNone() && EffectGroup == Other.EffectGroup);
	}
};
