/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MT2FireworkActor.generated.h"

class AMT2PlayerCharacter;
class UMT2FireworkItemTemplate;
class UParticleSystem;
class UParticleSystemComponent;
class USoundBase;
struct FMT2FireworkBurst;

// Client-only rocket: accelerates straight to its destination, spiralling, then bursts there.
UCLASS(NotBlueprintable)
class METIN2_API AMT2FireworkActor : public AActor
{
	GENERATED_BODY()

public:
	AMT2FireworkActor();
	static AMT2FireworkActor* Launch(AMT2PlayerCharacter& Launcher, const UMT2FireworkItemTemplate& Item,
		const FMT2FireworkBurst& Burst, const FVector& Destination);
	virtual void Tick(float DeltaSeconds) override;

private:
	void Explode();

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UParticleSystemComponent> Flight;
	UPROPERTY(Transient)
	TObjectPtr<UParticleSystem> BurstEffect;
	UPROPERTY(Transient)
	TObjectPtr<USoundBase> BurstSound;

	FVector Origin = FVector::ZeroVector;
	FVector Direction = FVector::UpVector;
	FVector Side = FVector::RightVector;
	float TravelDistance = 0.0f;
	float SpinDegreesPerSecond = 0.0f;
	float ElapsedSeconds = 0.0f;
};
