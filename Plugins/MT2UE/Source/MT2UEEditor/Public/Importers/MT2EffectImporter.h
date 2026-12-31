/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "CoreMinimal.h"
#include "API/MT2ImporterInterface.h"

class UParticleSystem;

class FMT2EffectImporter : public FMT2ImporterBase
{
public:
	FMT2EffectImporter();

	virtual bool Discover(const FMT2ImportContext& Context, const FMT2AssetScanResult& ScanResult, FMT2ImportDiscovery& OutDiscovery) const override;
	virtual bool Import(const FMT2ImportRequest& Request, FMT2ImportResult& OutResult) override;

	static FString BuildDestinationPath(const FMT2ImportContext& Context, const FMT2AssetRecord& Record);
	static FString BuildObjectPath(const FMT2ImportContext& Context, const FMT2AssetRecord& Record);
	/** Where a script or an effect mesh points to on disk. */
	static FString ResolveMeshFile(const FMT2ImportContext& Context, const FMT2AssetRecord& Record, FString Reference);
	static void BuildMeshPaths(const FMT2ImportContext& Context, const FString& MeshFile, int32 Object, FString& OutMesh, FString& OutData);
	/** Writes what several effects share (materials, animated meshes, missing pictures), so that they can be imported in parallel. */
	static bool PrepareShared(const FMT2ImportContext& Context, FMT2ImportResult& OutResult);
	static bool RepairModuleOwnership(UParticleSystem* ParticleSystem, FString& OutError);
};
