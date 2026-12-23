/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/


#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "Marriage/MT2MarriageTypes.h"
#include "MT2MarriageComponent.generated.h"

class APostProcessVolume;
class UAudioComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FMT2MarriageChangedSignature);

// The owner's view of its marriage, on the PlayerState. UMT2MarriageSubsystem decides everything and
// writes the snapshot; this component shows it, including the music and the night of a wedding party.
UCLASS(ClassGroup = "MT2", meta = (BlueprintSpawnableComponent))
class METIN2_API UMT2MarriageComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMT2MarriageComponent();
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintPure, Category = "Marriage")
	const FMT2MarriageSnapshot& GetSnapshot() const { return Snapshot; }

	// Server only.
	void SetSnapshot(const FMT2MarriageSnapshot& NewSnapshot);

	UPROPERTY(BlueprintAssignable, Category = "Marriage")
	FMT2MarriageChangedSignature OnMarriageChanged;

private:
	UFUNCTION() void OnRep_Snapshot();
	UFUNCTION() void RestartMusic();
	bool IsLocallyOwned() const;
	void RefreshParty(bool bMusic, bool bNight);

	UPROPERTY(ReplicatedUsing = OnRep_Snapshot)
	FMT2MarriageSnapshot Snapshot;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> Music;

	UPROPERTY(Transient)
	TObjectPtr<APostProcessVolume> Night;
};
