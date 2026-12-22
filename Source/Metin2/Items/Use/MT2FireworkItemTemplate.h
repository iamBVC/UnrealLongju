/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once
#include "Items/Use/MT2ItemActionTemplate.h"
#include "MT2FireworkItemTemplate.generated.h"

class UParticleSystem;
class USoundBase;

USTRUCT(BlueprintType)
struct METIN2_API FMT2FireworkBurst
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Firework")
	TSoftObjectPtr<UParticleSystem> Effect;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Firework")
	TSoftObjectPtr<USoundBase> Sound;

	// How fast the rocket spirals around its path.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Firework", meta = (Units = "deg"))
	float SpinDegreesPerSecond = 300.0f;
};

// Legacy fireworks 50100-50106 and the random firework 71013. The server picks the burst and the
// destination, so every player nearby sees the same rocket; the flight itself is only visual.
UCLASS(Blueprintable)
class METIN2_API UMT2FireworkItemTemplate : public UMT2ItemActionTemplate
{
	GENERATED_BODY()

public:
	virtual EMT2ItemUseExecution ExecuteUse(
		AMT2PlayerCharacter& Character, UMT2InventoryComponent& Inventory,
		int32 InventorySlot) const override;
	virtual void PlayUseVisual(AMT2PlayerCharacter& Character, int32 Variant, const FVector& Location) const override;

	// One entry is always used; with several entries each launch picks one at random.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Firework")
	TArray<FMT2FireworkBurst> Bursts;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Firework")
	TSoftObjectPtr<UParticleSystem> FlightEffect;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Firework")
	TSoftObjectPtr<USoundBase> FlightSound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Firework", meta = (Units = "cm"))
	FVector2D FlightDistance = FVector2D(2000.0, 5000.0);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Firework", meta = (Units = "cm"))
	FVector2D BurstHeight = FVector2D(1000.0, 2500.0);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Firework", meta = (ClampMin = "0", ClampMax = "180", Units = "deg"))
	float SpreadDegrees = 30.0f;
};
