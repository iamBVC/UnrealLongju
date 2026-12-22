/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "World/MT2PlayerTravel.h"

#include "Characters/MT2PlayerCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Config/MT2PathSettings.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Game/MT2GameStateBase.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameModeBase.h"
#include "HAL/IConsoleManager.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Player/MT2PlayerController.h"
#include "Player/MT2PlayerState.h"
#include "Quests/MT2QuestTableAsset.h"
#include "World/MT2MapPresentationActor.h"
#include "World/MT2MapUtils.h"

DEFINE_LOG_CATEGORY_STATIC(LogMT2PlayerTravel, Log, All);

#if WITH_EDITOR
namespace
{
	FString ResolvePIEWorldPackage(const FMT2QuestMapDefinition& Map)
	{
		TArray<FString> Candidates;
		if (!Map.WorldPackagePath.IsEmpty())
		{
			Candidates.Add(Map.WorldPackagePath);
		}
		Candidates.AddUnique(UMT2PathSettings::Format(TEXT("GameMapTemplate"), TEXT("%s"), *FPaths::GetCleanFilename(Map.MapId)));

		// Old server and client identifiers sometimes differ. atlasinfo.txt and server Setting.txt
		// share the authoritative global origin and dimensions, so use those instead of aliases.
		TArray<FString> AtlasLines;
		const FString AtlasPath =
			UMT2PathSettings::Path(TEXT("Legacy_atlasinfo"));
		if (FFileHelper::LoadFileToStringArray(AtlasLines, *AtlasPath))
		{
			for (FString Line : AtlasLines)
			{
				int32 CommentIndex = Line.Find(TEXT("#"));
				if (CommentIndex != INDEX_NONE)
				{
					Line.LeftInline(CommentIndex);
				}
				TArray<FString> Parts;
				Line.ParseIntoArrayWS(Parts);
				if (Parts.Num() < 5)
				{
					continue;
				}
				Parts[0].RemoveFromStart(FString::Chr(static_cast<TCHAR>(0xFEFF)));

				const FVector2D Origin(FCString::Atod(*Parts[1]), FCString::Atod(*Parts[2]));
				const FVector2D Size(FCString::Atod(*Parts[3]) * 128.0 * 200.0,
					FCString::Atod(*Parts[4]) * 128.0 * 200.0);
				if (Origin.Equals(Map.GlobalOrigin, 1.0) && Size.Equals(Map.WorldSize, 1.0))
				{
					Candidates.AddUnique(UMT2PathSettings::Format(TEXT("GameMapTemplate"), TEXT("%s"), *FPaths::GetCleanFilename(Parts[0])));
				}
			}
		}

		return MT2MapUtils::ResolvePIEWorldPackage(Candidates);
	}

	bool TravelInPIE(
		AMT2PlayerCharacter& Player, const FMT2QuestMapDefinition& Map,
		const FVector2D& Position)
	{
		UWorld* World = Player.GetWorld();
		if (!World || World->WorldType != EWorldType::PIE)
		{
			return false;
		}
		if (MT2MapUtils::HasPendingPIETravel(*World))
		{
			UE_LOG(LogMT2PlayerTravel, Display, TEXT("PIE travel already pending; keeping the first warp request."));
			return true;
		}
		const FString TargetPackage = ResolvePIEWorldPackage(Map);
		if (TargetPackage.IsEmpty())
		{
			UE_LOG(LogMT2PlayerTravel, Error,
				TEXT("PIE map %s has no imported world package."), *Map.MapId);
			return false;
		}
		if (IConsoleVariable* AllowPIESeamlessTravel =
			IConsoleManager::Get().FindConsoleVariable(TEXT("net.AllowPIESeamlessTravel")))
		{
			AllowPIESeamlessTravel->Set(1, ECVF_SetByCode);
		}
		if (AGameModeBase* GameMode = World->GetAuthGameMode())
		{
			GameMode->bUseSeamlessTravel = true;
		}
		const FString TravelUrl = FString::Printf(
			TEXT("%s?pie_portal_x=%.9g?pie_portal_y=%.9g?SeamlessTravel"),
			*TargetPackage, Position.X, Position.Y);
		UE_LOG(LogMT2PlayerTravel, Display,
			TEXT("PIE traveling from server map id %s to world %s at %.0f, %.0f."),
			*Map.MapId, *TargetPackage, Position.X, Position.Y);
		return World->ServerTravel(TravelUrl, true);
	}
}
#endif

const FMT2QuestMapDefinition* MT2PlayerTravel::FindCurrentMap(const AMT2PlayerCharacter& Player)
{
	const UMT2QuestTableAsset* Tables = LoadObject<UMT2QuestTableAsset>(nullptr, UMT2QuestTableAsset::GetAssetPath());
	UWorld* World = Player.GetWorld();
	if (!Tables || !World)
	{
		return nullptr;
	}
	if (const auto* GameState = World->GetGameState<AMT2GameStateBase>(); GameState && !GameState->GetMapId().IsEmpty())
	{
		if (const FMT2QuestMapDefinition* Map = Tables->FindMapById(FPackageName::GetShortName(GameState->GetMapId())))
		{
			return Map;
		}
	}
	for (TActorIterator<AMT2MapPresentationActor> It(World); It; ++It)
	{
		// Server and client map names can differ, so the index is the safer key.
		const FMT2QuestMapDefinition* Map = It->MapIndex > 0 ? Tables->FindMapByIndex(It->MapIndex) : nullptr;
		if (!Map && !It->MapId.IsEmpty())
		{
			Map = Tables->FindMapById(FPackageName::GetShortName(It->MapId));
		}
		if (Map)
		{
			return Map;
		}
	}
	return Tables->FindMapById(FPackageName::GetShortName(World->GetOutermost()->GetName()));
}

bool MT2PlayerTravel::TeleportOnCurrentMap(AMT2PlayerCharacter& Player, const FVector2D& Position)
{
	UWorld* World = Player.GetWorld();
	FHitResult GroundHit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(MT2PlayerTravelGround), false, &Player);
	const FVector Start(Position.X, Position.Y, 1000000.0);
	const FVector End(Position.X, Position.Y, -1000000.0);
	if (!World || !World->LineTraceSingleByObjectType(
		GroundHit, Start, End, FCollisionObjectQueryParams(ECC_WorldStatic), Params))
	{
		return false;
	}
	const UCapsuleComponent* Capsule = Player.GetCapsuleComponent();
	const float HalfHeight = Capsule ? Capsule->GetScaledCapsuleHalfHeight() : 90.0f;
	Player.GetCharacterMovement()->StopMovementImmediately();
	return Player.SetActorLocation(
		GroundHit.ImpactPoint + FVector(0.0, 0.0, HalfHeight + 2.0), false, nullptr,
		ETeleportType::ResetPhysics);
}

bool MT2PlayerTravel::TravelTo(AMT2PlayerCharacter& Player, const FMT2QuestMapDefinition& Map,
	const FVector2D& Position, TFunction<void()> OnFailed)
{
	if (!Player.HasAuthority())
	{
		return false;
	}
	if (const FMT2QuestMapDefinition* Current = FindCurrentMap(Player); Current && Current->MapIndex == Map.MapIndex)
	{
		return TeleportOnCurrentMap(Player, Position);
	}

	AMT2PlayerController* Controller = Cast<AMT2PlayerController>(Player.GetController());
#if WITH_EDITOR
	if (Player.GetWorld() && Player.GetWorld()->WorldType == EWorldType::PIE)
	{
		if (TravelInPIE(Player, Map, Position))
		{
			return true;
		}
		UE_LOG(LogMT2PlayerTravel, Error, TEXT("PIE travel to %s failed."), *Map.MapId);
		if (Controller)
		{
			Controller->SendSystemChatMessage(TEXT("That destination map is not imported in this PIE project."));
		}
		return false;
	}
#endif

	AMT2PlayerState* State = Player.GetPlayerState<AMT2PlayerState>();
	if (!Controller || !State || Controller->IsMapTransferPending())
	{
		return false;
	}
	State->SetPendingSpawnLocation(Position);
	const AMT2GameStateBase* GameState = Player.GetWorld()->GetGameState<AMT2GameStateBase>();
	const int32 Channel = GameState ? GameState->GetServerChannel() : 0;
	if (!Controller->RequestMapTransferFromServer(Map.MapId, Channel, false, true, MoveTemp(OnFailed)))
	{
		State->ClearPendingSpawnLocation();
		return false;
	}
	return true;
}
