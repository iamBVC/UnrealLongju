/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "MT2ImportEffectsCommandlet.h"

#include "API/MT2ImportPipeline.h"
#include "Config/MT2PathSettings.h"
#include "Importers/MT2EffectImporter.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "Particles/ParticleSystem.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

UMT2ImportEffectsCommandlet::UMT2ImportEffectsCommandlet()
{
	IsClient = false;
	IsEditor = true;
	IsServer = false;
	LogToConsole = true;
}

/**
 * -Shared             writes the materials, meshes and pictures effects have in common; run it first
 * -Only=a_b           only effects whose path contains one of the texts (separated by +)
 * -Shard=1 -Shards=4  one part of the work, so that several can run at the same time
 */
int32 UMT2ImportEffectsCommandlet::Main(const FString& Params)
{
	FMT2ImportContext Context;
	Context.SourceRoot = UMT2PathSettings::Path(TEXT("LegacyDumpRoot"));
	Context.WorkingDirectory = UMT2PathSettings::Path(TEXT("ImporterWorkingDirectory"));
	Context.bReplaceExisting = true;
	FParse::Value(*Params, TEXT("Source="), Context.SourceRoot);
	FParse::Value(*Params, TEXT("Destination="), Context.DestinationRoot);
	FMT2AssetScanResult Scan;
	FString Error;
	if (!FMT2AssetScanner().Scan(Context.SourceRoot, Scan, Error))
	{
		UE_LOG(LogTemp, Error, TEXT("[Effects] %s"), *Error);
		return 1;
	}
	Context.ScanResult = &Scan;

	int32 Imported = 0;
	int32 Failed = 0;
	auto Report = [&](const FMT2ImportResult& Result)
	{
		for (const FMT2ImportMessage& Message : Result.Messages)
		{
			UE_LOG(LogTemp, Display, TEXT("[Effects] %s (%s)"), *Message.Text, *Message.SourcePath);
		}
		Imported += Result.ItemsImported;
		Failed += Result.bSucceeded ? 0 : 1;
	};
	if (FParse::Param(*Params, TEXT("Shared")))
	{
		FMT2ImportResult Result;
		// Pictures that already exist stay as they are.
		Context.bReplaceExisting = false;
		FMT2EffectImporter::PrepareShared(Context, Result);
		Report(Result);
		UE_LOG(LogTemp, Display, TEXT("[Effects] Shared: %d meshes, failed %d"), Imported, Failed);
		return Failed ? 1 : 0;
	}

	FString Only;
	FParse::Value(*Params, TEXT("Only="), Only);
	TArray<FString> Parts;
	Only.ParseIntoArray(Parts, TEXT("+"));
	int32 Shard = 0;
	int32 Shards = 1;
	FParse::Value(*Params, TEXT("Shard="), Shard);
	FParse::Value(*Params, TEXT("Shards="), Shards);
	TArray<FMT2AssetRecord> Records = Scan.GetRecordsByKind(EMT2AssetKind::EffectScript);
	Records.RemoveAll([&](const FMT2AssetRecord& Record)
	{
		return !Parts.IsEmpty() && !Parts.ContainsByPredicate([&](const FString& Part) { return Record.ContentPath.Contains(Part); });
	});
	// The scan has no fixed order, and every process has to cut the same list.
	Records.Sort([](const FMT2AssetRecord& A, const FMT2AssetRecord& B) { return A.AbsolutePath < B.AbsolutePath; });
	for (int32 Index = Shard; Index < Records.Num(); Index += FMath::Max(Shards, 1))
	{
		FMT2ImportRequest Request;
		Request.Context = Context;
		Request.Selection.Domain = EMT2ImportDomain::Effects;
		Request.Selection.AssetRecords.Add(Records[Index]);
		FMT2ImportResult Result;
		FMT2EffectImporter().Import(Request, Result);
		if (Result.bSucceeded && !Result.CreatedPackages.IsEmpty())
		{
			UParticleSystem* System = FindObject<UParticleSystem>(nullptr, *Result.CreatedPackages[0]);
			// A new package counts as half loaded when a file of that name shows up on disk meanwhile.
			if (System) { System->GetOutermost()->MarkAsFullyLoaded(); }
			FSavePackageArgs Args;
			Args.TopLevelFlags = RF_Public | RF_Standalone;
			if (!System || !UPackage::SavePackage(System->GetOutermost(), System, *FPackageName::LongPackageNameToFilename(
				System->GetOutermost()->GetName(), FPackageName::GetAssetPackageExtension()), Args))
			{
				Result.AddError(TEXT("Could not save the effect."), Records[Index].AbsolutePath);
				Result.bSucceeded = false;
			}
		}
		Report(Result);
		if ((Index / Shards) % 40 == 39) { CollectGarbage(RF_NoFlags); }
	}
	UE_LOG(LogTemp, Display, TEXT("[Effects] Imported %d of %d, failed %d"), Imported, Records.Num(), Failed);
	return Failed ? 1 : 0;
}
