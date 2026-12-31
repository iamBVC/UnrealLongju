/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "CoreMinimal.h"
#include "Items/MT2ItemTypes.h"
#include "Items/Types/MT2AutoRecoveryTypes.h"

struct FMT2ImportedLootCrateReward
{
	EMT2LootCrateRewardKind Kind = EMT2LootCrateRewardKind::Item;
	int32 Vnum = 0;
	int64 Count = 0;
	int32 Weight = 0;
	int32 RarePercent = 0;
	// Mobs rewards: one VNUM per mob, repeats included.
	TArray<int32> MobVnums;
};

struct FMT2ItemImportRecord
{
	FMT2ItemDefinition Definition;
	TArray<FMT2ImportedLootCrateReward> LootCrateRewards;
	bool bLootCrateIndependentRolls = false;
	int32 MountVnum = 0;
	int32 MountDurationSeconds = 0;
	FMT2ItemApply MountBonus;
	int32 MountMinimumPlayerLevel = 0;
	bool bConsumeMountItem = false;
	FMT2BlendDefinition Blend;
	FMT2FishDefinition Fish;
	// Unique items: the special_item_group they belong to, and the effect shown when they are put on.
	int32 SpecialItemGroup = 0;
	FString EquipEffect;
};

struct FMT2ItemImportResult
{
	int32 ItemBlueprintsCreated = 0;
	int32 ItemBlueprintsUpdated = 0;
	int32 Skipped = 0;
	TArray<FString> Errors;

	FString BuildSummary() const;
};

class FMT2ItemImporter
{
public:
	static bool ParseBlendTable(const FString& Text, TMap<int32, FMT2BlendDefinition>& OutDefinitions, FString& OutError);
	static bool ParseFishTable(const FString& Text, TMap<int32, FMT2FishDefinition>& OutDefinitions, FString& OutError);
	static bool LoadFishTable(const FString& Path, TMap<int32, FMT2FishDefinition>& OutDefinitions, FString& OutError);
	static bool ImportHairCatalog(const FString& SourceRoot, const FString& DestinationRoot, FString& OutError);
	// Gives the existing outfit Blueprints their body models and changes nothing else in them.
	static bool ImportOutfitBodies(const TArray<FMT2ItemImportRecord>& Records, const FString& DestinationRoot, FString& OutError);
	static bool Discover(
		const FString& SourceRoot,
		const FString& DestinationRoot,
		TArray<FMT2ItemImportRecord>& OutRecords,
		TArray<FString>& OutWarnings,
		FString& OutError);

	static bool Import(
		const TArray<FMT2ItemImportRecord>& Records,
		const FString& DestinationRoot,
		TFunctionRef<bool()> ShouldCancel,
		FMT2ItemImportResult& OutResult);

	static FString BuildBlueprintObjectPath(const FString& DestinationRoot, const FMT2ItemDefinition& Definition);
	// USE_SPECIAL items whose legacy handler maps to a dedicated direct-use class; null for all others.
	static UClass* ResolveLegacyDirectUseClass(const FMT2ItemDefinition& Definition);
	static TOptional<EMT2AutoRecoveryResource> ResolveLegacyAutoRecoveryResource(const FMT2ItemDefinition& Definition);
	// Wearable unique items, except the ride seals that belong to the mount system.
	static bool IsWornUniqueItem(const FMT2ItemDefinition& Definition);
};
