/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "Items/MT2ItemTemplate.h"
#include "Mounts/MT2MountDefinition.h"
#include "MT2MountComponent.generated.h"

class AMT2PlayerCharacter;
class UMT2ItemUniqueSpecialRideTemplate;
class USkeletalMeshComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMT2MountedStateChangedSignature, bool, bMounted);

// Server-authoritative mounted state. The player remains the only possessed movement actor; the
// mount is a visual child, avoiding a second movement simulation and correction stream.
UCLASS(BlueprintType, ClassGroup = "MT2", meta = (BlueprintSpawnableComponent))
class METIN2_API UMT2MountComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMT2MountComponent();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintPure, Category = "Mount")
	bool IsMounted() const { return bMounted; }

	UFUNCTION(BlueprintPure, Category = "Mount")
	UMT2MountDefinition* GetMountDefinition() const { return MountDefinition.Get(); }

	UFUNCTION(BlueprintPure, Category = "Mount")
	USkeletalMeshComponent* GetMountMeshComponent() const { return MountMeshComponent; }

	UFUNCTION(BlueprintPure, Category = "Mount")
	EMT2MountKind GetMountedKind() const { return MountedKind; }

	// Compatibility reads used by imported legacy quests. Zero unless a special mount is being ridden.
	UFUNCTION(BlueprintPure, Category = "Mount")
	int32 GetCalledSpecialMountVnum() const;

	UFUNCTION(BlueprintPure, Category = "Mount")
	int32 GetCalledSpecialMountRemainingSeconds() const;
	UFUNCTION(BlueprintPure, Category = "Mount|Horse") bool HasCalledHorse() const { return !CalledHorseDefinition.IsNull(); }

	UFUNCTION(BlueprintPure, Category = "Mount|Combat")
	bool CanAttackWhileMounted() const;

	UFUNCTION(BlueprintPure, Category = "Mount|Combat")
	bool CanUseHorseSkills() const;

	UFUNCTION(Server, Reliable, BlueprintCallable, BlueprintAuthorityOnly, Category = "Mount")
	void ServerDismount();

	// Old-client Ctrl+G/Ctrl+H actions carry no asset reference. Ctrl+G gets off any mount, or rides the
	// called horse or else the first ride seal in the bag; Ctrl+H only concerns the horse.
	UFUNCTION(Server, Reliable, BlueprintCallable, Category = "Mount")
	void ServerToggleSpecialMount();

	UFUNCTION(Server, Reliable, BlueprintCallable, Category = "Mount")
	void ServerToggleHorse();

	// Server-only. Gets off at the player's request. A worn seal goes back to the bag; without room for
	// it the player keeps riding and the result is false.
	bool Dismount();

	// Server-only transition used by death, travel and future restricted-map policies.
	void ForceDismount();

	// Server-only validated transition used by inventory items and future horse progression.
	bool Mount(UMT2MountDefinition* Definition, int32 DurationSeconds = 0);
	// Bonus applies to the rider until the dismount.
	bool CallSpecialMount(UMT2MountDefinition* Definition, int32 DurationSeconds, const FMT2ItemApply& Bonus);

	// Server-only. Whether a ride seal can be used now; tells the player why not.
	bool CanUseSeal() const;
	// Server-only. Rides the worn seal, or gets off when it is no longer worn.
	void SyncWornSeal();

	// Everything the current mount grants to its rider.
	TArray<FMT2ItemApply> GetRiderBonuses() const;

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Mount")
	void SetCalledHorse(UMT2MountDefinition* Definition);

	UPROPERTY(BlueprintAssignable, Category = "Mount")
	FMT2MountedStateChangedSignature OnMountedStateChanged;

private:
	UFUNCTION()
	void OnRep_MountedState();

	void ApplyMountedState();
	void EnsureVisualComponent();
	AMT2PlayerCharacter* GetPlayerCharacter() const;

	UPROPERTY(ReplicatedUsing = OnRep_MountedState)
	bool bMounted = false;

	UPROPERTY(ReplicatedUsing = OnRep_MountedState)
	TSoftObjectPtr<UMT2MountDefinition> MountDefinition;

	UPROPERTY(ReplicatedUsing = OnRep_MountedState)
	EMT2MountKind MountedKind = EMT2MountKind::SpecialMount;

	UPROPERTY(EditDefaultsOnly, Category = "Mount|Horse")
	TSoftObjectPtr<UMT2MountDefinition> CalledHorseDefinition;

	const UMT2ItemUniqueSpecialRideTemplate* FindWornSeal(int32* OutWearPosition = nullptr) const;
	bool IsMapBlocked() const;
	bool Notify(const TCHAR* Message) const;

	UPROPERTY(Transient)
	FMT2ItemApply SpecialMountBonus;

	// The worn seal that provides the current mount.
	UPROPERTY(Transient)
	TObjectPtr<const UMT2ItemUniqueSpecialRideTemplate> RiddenSeal;

	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> MountMeshComponent;

	FTransform StandingMeshTransform = FTransform::Identity;
	uint8 StandingNetworkSmoothingMode = 0;
	FTimerHandle MountExpiryTimer;
};
