/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "Effects/MT2MotionEffectComponent.h"

#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "Particles/ParticleSystem.h"
#include "Particles/ParticleSystemComponent.h"
#include "TimerManager.h"

namespace
{
	/**
	 * Imported effects share the axes of imported meshes and bones (the original's, mirrored along X), so an effect
	 * attached to a mesh or bone needs no rotation. Motion events keep their place as (-Y, X, Z) of the original.
	 */
	FVector ToMeshAxes(const FVector& EventLocation)
	{
		return FVector(-EventLocation.Y, -EventLocation.X, EventLocation.Z);
	}
}

UMT2MotionEffectComponent::UMT2MotionEffectComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UMT2MotionEffectComponent::PlayMotionEffects(UAnimSequence* Animation, float PlayRate, AActor* Target)
{
	StopPendingMotionEffects();
	SkillTarget = Target;
	if (!Animation || !GetWorld() || GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	const UMT2AnimationMotionData* MotionData =
		Animation->GetAssetUserData<UMT2AnimationMotionData>();
	if (!MotionData)
	{
		return;
	}

	const float SafePlayRate = FMath::Max(FMath::Abs(PlayRate), 0.01f);
	for (const FMT2MotionEffectEvent& Event : MotionData->EffectEvents)
	{
		if (Event.Effect.IsNull())
		{
			continue;
		}
		const float Delay = FMath::Max(0.0f, Event.TimeSeconds / SafePlayRate);
		if (Delay <= UE_SMALL_NUMBER)
		{
			SpawnMotionEffect(Event);
			continue;
		}

		FTimerHandle& Handle = PendingEffectTimers.AddDefaulted_GetRef();
		GetWorld()->GetTimerManager().SetTimer(
			Handle,
			FTimerDelegate::CreateUObject(this, &UMT2MotionEffectComponent::SpawnMotionEffect, Event),
			Delay, false);
	}
}

void UMT2MotionEffectComponent::StopPendingMotionEffects()
{
	if (UWorld* World = GetWorld())
	{
		for (FTimerHandle& Handle : PendingEffectTimers)
		{
			World->GetTimerManager().ClearTimer(Handle);
		}
	}
	PendingEffectTimers.Reset();

	// Motion effects are transient. Stop emission when their owning animation ends or changes;
	// particles already alive keep their authored lifetime/alpha curve and fade naturally.
	for (UParticleSystemComponent* Effect : ActiveMotionEffects)
	{
		if (IsValid(Effect))
		{
			Effect->DeactivateSystem();
		}
	}
	ActiveMotionEffects.Reset();
}

void UMT2MotionEffectComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopPendingMotionEffects();
	Super::EndPlay(EndPlayReason);
}

USkeletalMeshComponent* UMT2MotionEffectComponent::ResolveOwnerMesh() const
{
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	return Character ? Character->GetMesh() : GetOwner()
		? GetOwner()->FindComponentByClass<USkeletalMeshComponent>() : nullptr;
}

FName UMT2MotionEffectComponent::FindImportedBone(const USkeletalMeshComponent& Mesh, FName OriginalName)
{
	if (OriginalName.IsNone() || Mesh.DoesSocketExist(OriginalName)) { return OriginalName; }
	const FName Imported(*OriginalName.ToString().Replace(TEXT(" "), TEXT("_")));
	return Mesh.DoesSocketExist(Imported) ? Imported : NAME_None;
}

void UMT2MotionEffectComponent::SpawnOnTarget(const FMT2MotionEffectEvent& Event) const
{
	const AActor* Target = SkillTarget.Get();
	UParticleSystem* Effect = Target ? Event.Effect.LoadSynchronous() : nullptr;
	if (!Effect || Target->IsHidden()) { return; }
	const ACharacter* Character = Cast<ACharacter>(Target);
	USceneComponent* Base = Character ? Character->GetMesh() : Target->GetRootComponent();
	const FVector Place = ToMeshAxes(Event.RelativeLocation);
	// Not tracked: it stays when the user's own animation ends.
	if (Event.bFollow && Base)
	{
		UGameplayStatics::SpawnEmitterAttached(Effect, Base, NAME_None, Place, FRotator::ZeroRotator,
			FVector::OneVector, EAttachLocation::KeepRelativeOffset, true, EPSCPoolMethod::AutoRelease, true);
	}
	else
	{
		// The original aims at the middle of the target.
		UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), Effect, Target->GetActorLocation() + Place,
			FRotator::ZeroRotator, FVector::OneVector, true, EPSCPoolMethod::AutoRelease, true);
	}
}

void UMT2MotionEffectComponent::SpawnMotionEffect(FMT2MotionEffectEvent Event)
{
	if (Event.bOnTarget)
	{
		SpawnOnTarget(Event);
		return;
	}
	UParticleSystem* Effect = Event.Effect.LoadSynchronous();
	AActor* Owner = GetOwner();
	UWorld* World = GetWorld();
	USkeletalMeshComponent* Mesh = ResolveOwnerMesh();
	if (!Effect || !Owner || !World)
	{
		return;
	}

	const FVector Place = ToMeshAxes(Event.RelativeLocation);
	if (Event.bIndependent)
	{
		// The original places it from the feet, which is where the mesh stands; the actor's middle is higher up.
		const FTransform& Base = Mesh ? Mesh->GetComponentTransform() : Owner->GetActorTransform();
		const FVector Location = Base.TransformPosition(Place);
		const FQuat Rotation = Base.GetRotation();
		TrackMotionEffect(UGameplayStatics::SpawnEmitterAtLocation(
			World, Effect, Location, Rotation.Rotator(), FVector::OneVector,
			true, EPSCPoolMethod::AutoRelease, true));
		return;
	}

	if (Event.bAttach && Mesh && !Event.BoneName.IsNone())
	{
		const FName Bone = FindImportedBone(*Mesh, Event.BoneName);
		if (Event.bFollow)
		{
			TrackMotionEffect(UGameplayStatics::SpawnEmitterAttached(
				Effect, Mesh, Bone, Place, FRotator::ZeroRotator,
				FVector::OneVector, EAttachLocation::KeepRelativeOffset,
				true, EPSCPoolMethod::AutoRelease, true));
		}
		else
		{
			// The original shows nothing without the bone, and moves the effect along the axes of the body, not of the bone.
			if (Bone.IsNone()) { return; }
			const FTransform BoneInMesh = Mesh->GetSocketTransform(Bone, RTS_Component);
			const FTransform Start = FTransform(BoneInMesh.GetRotation(), BoneInMesh.GetLocation() + Place) * Mesh->GetComponentTransform();
			TrackMotionEffect(UGameplayStatics::SpawnEmitterAtLocation(
				World, Effect, Start.GetLocation(), Start.Rotator(), FVector::OneVector,
				true, EPSCPoolMethod::AutoRelease, true));
		}
		return;
	}

	USceneComponent* AttachComponent = Mesh ? Cast<USceneComponent>(Mesh) : Owner->GetRootComponent();
	if (AttachComponent)
	{
		TrackMotionEffect(UGameplayStatics::SpawnEmitterAttached(
			Effect, AttachComponent, NAME_None, Place, FRotator::ZeroRotator,
			FVector::OneVector, EAttachLocation::KeepRelativeOffset,
			true, EPSCPoolMethod::AutoRelease, true));
	}
}

void UMT2MotionEffectComponent::TrackMotionEffect(UParticleSystemComponent* Effect)
{
	if (Effect)
	{
		ActiveMotionEffects.Add(Effect);
	}
}
