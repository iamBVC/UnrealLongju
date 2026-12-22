#pragma once

#include "Items/Templates/MT2ItemUniqueTemplate.h"
#include "MT2ItemUniqueSpecialRideTemplate.generated.h"

class UMT2MountDefinition;

/**
 * Legacy item-proto variant UNIQUE_SPECIAL_RIDE (ordinal 2).
 * A ride seal: worn like jewellery, it mounts the player until it is taken off or worn out.
 */
UCLASS(Blueprintable)
class METIN2_API UMT2ItemUniqueSpecialRideTemplate : public UMT2ItemUniqueTemplate
{
	GENERATED_BODY()

public:
	// Ridden for as long as the seal is worn.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mount")
	TSoftObjectPtr<UMT2MountDefinition> MountDefinition;

	// Granted while riding.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mount")
	FMT2ItemApply MountBonus;
};

