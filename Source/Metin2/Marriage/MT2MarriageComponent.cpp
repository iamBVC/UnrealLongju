/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/


#include "Marriage/MT2MarriageComponent.h"

#include "Audio/MT2AudioUserSettings.h"
#include "Components/AudioComponent.h"
#include "Config/MT2GameplaySettings.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"

UMT2MarriageComponent::UMT2MarriageComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UMT2MarriageComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(UMT2MarriageComponent, Snapshot, COND_OwnerOnly);
}

void UMT2MarriageComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	RefreshParty(false, false);
	Super::EndPlay(EndPlayReason);
}

void UMT2MarriageComponent::SetSnapshot(const FMT2MarriageSnapshot& NewSnapshot)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || Snapshot == NewSnapshot)
	{
		return;
	}
	Snapshot = NewSnapshot;
	OnRep_Snapshot();
}

void UMT2MarriageComponent::OnRep_Snapshot()
{
	if (IsLocallyOwned())
	{
		RefreshParty(Snapshot.bWeddingMusic, Snapshot.bWeddingNight);
	}
	OnMarriageChanged.Broadcast();
}

bool UMT2MarriageComponent::IsLocallyOwned() const
{
	const APlayerState* State = Cast<APlayerState>(GetOwner());
	const APlayerController* Controller = State ? State->GetPlayerController() : nullptr;
	return Controller && Controller->IsLocalController();
}

void UMT2MarriageComponent::RefreshParty(bool bMusic, bool bNight)
{
	if (bMusic && !Music)
	{
		Music = NewObject<UAudioComponent>(this);
		Music->bAutoActivate = false;
		Music->bAllowSpatialization = false;
		Music->bIsUISound = true;
		Music->SetSound(UMT2GameplaySettings::Get().WeddingMusic.LoadSynchronous());
		Music->SetVolumeMultiplier(FMT2AudioUserSettings::GetMusicVolume());
		Music->OnAudioFinished.AddDynamic(this, &UMT2MarriageComponent::RestartMusic);
		Music->RegisterComponentWithWorld(GetWorld());
		Music->Play();
	}
	else if (!bMusic && Music)
	{
		Music->OnAudioFinished.RemoveAll(this);
		Music->Stop();
		Music->DestroyComponent();
		Music = nullptr;
	}

	if (bNight && !Night && GetWorld())
	{
		// Only this client sees it: other parties may share the map.
		FActorSpawnParameters Parameters;
		Parameters.ObjectFlags |= RF_Transient;
		Night = GetWorld()->SpawnActor<APostProcessVolume>(Parameters);
		if (Night)
		{
			Night->bUnbound = true;
			Night->Priority = 100.0f;
			Night->Settings.bOverride_ColorGain = true;
			Night->Settings.ColorGain = FVector4(0.22f, 0.28f, 0.5f, 1.0f);
		}
	}
	else if (!bNight && Night)
	{
		Night->Destroy();
		Night = nullptr;
	}
}

void UMT2MarriageComponent::RestartMusic()
{
	if (Music && Snapshot.bWeddingMusic)
	{
		Music->Play();
	}
}
