/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "CoreMinimal.h"

class UMaterialInstanceConstant;
class UMaterialInterface;
class UStaticMesh;
class UTexture;
class UTexture2D;
struct FMT2EffectMeshObject;

/** How an effect element is drawn, in the numbers of the original script (Direct3D 8 blend and texture operations). */
struct FMT2EffectLook
{
	bool bMesh = false;
	int32 SourceBlend = 5;
	int32 DestinationBlend = 2;
	int32 ColorOperation = 4;
	int32 Billboard = 0;
	bool bStretch = false;
	TArray<UTexture2D*> Frames;
	/** Only for meshes. */
	UTexture2D* MeshData = nullptr;
	int32 MeshRows = 1;
	int32 MeshPositionFrames = 1;
	int32 MeshCoordinateFrames = 1;
};

/** Writes the assets effects are drawn with. They are generated: an existing one at the same path is replaced. */
namespace MT2EffectAssets
{
	/** Frees the path of a generated asset, in memory and on disk. */
	bool MakeRoom(const FString& ObjectPath, FString& OutError);
	/** Creates the four shared materials again. */
	void BuildMasterMaterials();
	UMaterialInterface* LoadMasterMaterial(bool bMesh, bool bManyFrames);
	UMaterialInstanceConstant* CreateMaterial(const FString& ObjectPath, const FString& FramesObjectPath,
		const FMT2EffectLook& Look, FString& OutError);
	/** The mesh and, next to it, the texture that holds its animation. */
	bool CreateMesh(const FString& MeshObjectPath, const FString& DataObjectPath, const FMT2EffectMeshObject& Object, FString& OutError);
	/** Rows every frame takes in the animation texture. */
	int32 MeshDataRows(int32 VertexCount);
}
