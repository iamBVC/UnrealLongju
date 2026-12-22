/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once
#include "Items/Use/MT2ItemActionTemplate.h"
#include "MT2DetectorItemTemplate.generated.h"

class UParticleSystem;
class USoundBase;

// Arrow drawn around the user, pointing at what the detector senses.
UENUM(BlueprintType)
enum class EMT2DetectorSignal : uint8
{
	Found,
	Small,
	Medium,
	Large
};

// Shared part of the detectors: a limited number of uses per item and the pointing effects.
UCLASS(Abstract, Blueprintable)
class METIN2_API UMT2DetectorItemTemplate : public UMT2ItemActionTemplate
{
	GENERATED_BODY()

public:
	virtual void PlayUseVisual(AMT2PlayerCharacter& Character, int32 Variant, const FVector& Location) const override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Detector", meta = (ClampMin = "1"))
	int32 MaximumUses = 1;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Detector")
	TMap<EMT2DetectorSignal, TSoftObjectPtr<UParticleSystem>> SignalEffects;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Detector")
	TSoftObjectPtr<USoundBase> SignalSound;
};

// Legacy 27989 and 76006: points at the closest Metin stone of the map, for the user only.
UCLASS(Blueprintable)
class METIN2_API UMT2MetinDetectorItemTemplate : public UMT2DetectorItemTemplate
{
	GENERATED_BODY()

public:
	UMT2MetinDetectorItemTemplate() { MaximumUses = 6; }
	virtual EMT2ItemUseExecution ExecuteUse(
		AMT2PlayerCharacter& Character, UMT2InventoryComponent& Inventory,
		int32 InventorySlot) const override;
	// The original draws the middle arrow for the closest stones and the small one at mid range.
	static EMT2DetectorSignal GetSignal(double Distance);
};

USTRUCT(BlueprintType)
struct METIN2_API FMT2DetectorReward
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Reward")
	TSubclassOf<UMT2ItemTemplate> ItemTemplate;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Reward", meta = (ClampMin = "1"))
	int32 Count = 1;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Reward", meta = (ClampMin = "0", ClampMax = "100", Units = "Percent"))
	int32 ChancePercent = 0;
};

USTRUCT(BlueprintType)
struct METIN2_API FMT2DetectorRewardTier
{
	GENERATED_BODY()

	// This tier applies when the treasure is found within this many uses.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Reward", meta = (ClampMin = "1"))
	int32 WithinUses = 1;

	// Chances may add up to less than 100: the rest finds nothing, like the original tables.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Reward")
	TArray<FMT2DetectorReward> Rewards;
};

// Legacy 50004: hides a treasure somewhere on the map at the first use, then leads to it.
UCLASS(Blueprintable)
class METIN2_API UMT2TreasureDetectorItemTemplate : public UMT2DetectorItemTemplate
{
	GENERATED_BODY()

public:
	UMT2TreasureDetectorItemTemplate() { MaximumUses = 10; }
	virtual EMT2ItemUseExecution ExecuteUse(
		AMT2PlayerCharacter& Character, UMT2InventoryComponent& Inventory,
		int32 InventorySlot) const override;
	static EMT2DetectorSignal GetSignal(double Distance);
	const FMT2DetectorRewardTier* FindTier(int32 Uses) const;
	// Roll goes from 1 to 100. Null means nothing was found.
	static const FMT2DetectorReward* SelectReward(const FMT2DetectorRewardTier& Tier, int32 Roll);

	// Ordered by WithinUses.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Detector")
	TArray<FMT2DetectorRewardTier> RewardTiers;

	// Given when the detector runs out before the treasure is found.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Detector")
	TSubclassOf<UMT2ItemTemplate> ConsolationItem;
};
