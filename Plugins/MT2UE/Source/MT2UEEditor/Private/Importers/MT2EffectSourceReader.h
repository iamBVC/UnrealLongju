/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "CoreMinimal.h"

/** A group of an original effect script. Names are lower case, as the original reads them. */
struct FMT2EffectScriptGroup
{
	FString Name;
	TMap<FString, TArray<FString>> Values;
	TArray<FMT2EffectScriptGroup> Groups;

	const FMT2EffectScriptGroup* Find(const TCHAR* GroupName) const;
	/** The texts of a value or of a list; null when it is not in the script. */
	const TArray<FString>* Texts(const TCHAR* Key) const;
	float Float(const TCHAR* Key, float Default = 0.0f) const;
	int32 Int(const TCHAR* Key, int32 Default = 0) const;
	FVector3f Vector(const TCHAR* Key) const;
	FString Text(const TCHAR* Key) const;
};

/** One object of an original .mde mesh, unrolled to what Unreal can draw. */
struct FMT2EffectMeshObject
{
	FString Texture;
	/** Corners are shared where all frames allow it. */
	int32 VertexCount = 0;
	TArray<int32> Triangles;
	/** Frame after frame; a single one when nothing changes. In the original's axes. */
	TArray<FVector3f> Positions;
	TArray<FVector2f> Coordinates;
	TArray<float> FrameOpacity;

	int32 PositionFrames() const { return VertexCount > 0 ? Positions.Num() / VertexCount : 0; }
	int32 CoordinateFrames() const { return VertexCount > 0 ? Coordinates.Num() / VertexCount : 0; }
};

namespace MT2EffectSource
{
	bool ReadScript(const FString& Filename, FMT2EffectScriptGroup& OutRoot);
	bool ReadMesh(const FString& Filename, TArray<FMT2EffectMeshObject>& OutObjects, FString& OutError);
}
