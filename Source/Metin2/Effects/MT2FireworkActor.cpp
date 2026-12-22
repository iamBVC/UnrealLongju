/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "Effects/MT2FireworkActor.h"

#include "Audio/MT2SoundPlaybackSubsystem.h"
#include "Characters/MT2PlayerCharacter.h"
#include "Engine/World.h"
#include "Items/Use/MT2FireworkItemTemplate.h"
#include "Kismet/GameplayStatics.h"
#include "Particles/ParticleSystem.h"
#include "Particles/ParticleSystemComponent.h"
#include "Sound/SoundBase.h"

namespace
{
	// Legacy firecracker_*.msf.
	constexpr float LaunchHeight = 200.0f;
	constexpr float InitialSpeed = 500.0f;
	constexpr float Acceleration = 800.0f;
	constexpr float SwayPeriod = 0.4f;
	constexpr float SwayAmplitude = 150.0f;
}

AMT2FireworkActor::AMT2FireworkActor()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = false;
	SetActorEnableCollision(false);
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	Flight = CreateDefaultSubobject<UParticleSystemComponent>(TEXT("Flight"));
	Flight->SetupAttachment(RootComponent);
	Flight->bAutoActivate = false;
}

AMT2FireworkActor* AMT2FireworkActor::Launch(AMT2PlayerCharacter& Launcher, const UMT2FireworkItemTemplate& Item,
	const FMT2FireworkBurst& Burst, const FVector& Destination)
{
	UWorld* World = Launcher.GetWorld();
	if (!World || World->GetNetMode() == NM_DedicatedServer || Destination.ContainsNaN())
	{
		return nullptr;
	}
	const FVector Start = Launcher.GetActorLocation() + FVector(0.0, 0.0, LaunchHeight);
	FActorSpawnParameters Parameters;
	Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Parameters.ObjectFlags |= RF_Transient;
	AMT2FireworkActor* Rocket = World->SpawnActor<AMT2FireworkActor>(Start, FRotator::ZeroRotator, Parameters);
	if (!Rocket)
	{
		return nullptr;
	}
	const FVector Path = Destination - Start;
	Rocket->Origin = Start;
	Rocket->Direction = Path.GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
	Rocket->Side = FVector::CrossProduct(Rocket->Direction, FVector::UpVector).GetSafeNormal(UE_SMALL_NUMBER, FVector::RightVector);
	Rocket->TravelDistance = Path.Size();
	Rocket->SpinDegreesPerSecond = Burst.SpinDegreesPerSecond;
	Rocket->BurstEffect = Burst.Effect.LoadSynchronous();
	Rocket->BurstSound = Burst.Sound.LoadSynchronous();
	if (UParticleSystem* FlightTemplate = Item.FlightEffect.LoadSynchronous())
	{
		Rocket->Flight->SetTemplate(FlightTemplate);
		Rocket->Flight->Activate(true);
	}
	if (USoundBase* Sound = Item.FlightSound.LoadSynchronous())
	{
		UMT2SoundPlaybackSubsystem::PlayExclusiveAtLocation(&Launcher, Sound, Start);
	}
	return Rocket;
}

void AMT2FireworkActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	ElapsedSeconds += DeltaSeconds;
	const float Travelled = InitialSpeed * ElapsedSeconds + 0.5f * Acceleration * FMath::Square(ElapsedSeconds);
	if (Travelled >= TravelDistance)
	{
		Explode();
		return;
	}
	const FVector Location = Origin + Direction * Travelled;
	SetActorLocation(Location);
	const FVector SwayAxis = FQuat(Direction, FMath::DegreesToRadians(SpinDegreesPerSecond * ElapsedSeconds)).RotateVector(Side);
	Flight->SetWorldLocation(Location + SwayAxis * SwayAmplitude * FMath::Sin(UE_TWO_PI * ElapsedSeconds / SwayPeriod));
}

void AMT2FireworkActor::Explode()
{
	const FVector Location = Origin + Direction * TravelDistance;
	if (BurstEffect)
	{
		UGameplayStatics::SpawnEmitterAtLocation(
			GetWorld(), BurstEffect, Location, FRotator::ZeroRotator, FVector::OneVector, true, EPSCPoolMethod::AutoRelease, true);
	}
	if (BurstSound)
	{
		UMT2SoundPlaybackSubsystem::PlayExclusiveAtLocation(this, BurstSound, Location);
	}
	Destroy();
}
