/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "Items/Use/MT2ItemActionTemplate.h"

#include "Audio/MT2SoundPlaybackSubsystem.h"
#include "Characters/MT2PlayerCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Particles/ParticleSystem.h"
#include "Sound/SoundBase.h"

void UMT2ItemActionTemplate::PlayGroundVisual(const AMT2PlayerCharacter& Character,
	const TSoftObjectPtr<UParticleSystem>& Effect, const TSoftObjectPtr<USoundBase>& Sound, float Yaw)
{
	if (Character.GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	const FVector Feet = Character.GetActorLocation() -
		FVector(0.0, 0.0, Character.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	if (UParticleSystem* Particles = Effect.LoadSynchronous())
	{
		UGameplayStatics::SpawnEmitterAtLocation(Character.GetWorld(), Particles, Feet,
			FRotator(0.0f, Yaw, 0.0f) + Character.GetMesh()->GetRelativeRotation(), FVector::OneVector, true, EPSCPoolMethod::AutoRelease, true);
	}
	if (USoundBase* Audio = Sound.LoadSynchronous())
	{
		UMT2SoundPlaybackSubsystem::PlayExclusiveAtLocation(&Character, Audio, Feet);
	}
}

