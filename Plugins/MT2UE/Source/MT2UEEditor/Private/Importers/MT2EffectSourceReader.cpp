/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "Importers/MT2EffectSourceReader.h"

#include "Misc/FileHelper.h"

const FMT2EffectScriptGroup* FMT2EffectScriptGroup::Find(const TCHAR* GroupName) const
{
	return Groups.FindByPredicate([GroupName](const FMT2EffectScriptGroup& Group) { return Group.Name == GroupName; });
}

const TArray<FString>* FMT2EffectScriptGroup::Texts(const TCHAR* Key) const { return Values.Find(Key); }

float FMT2EffectScriptGroup::Float(const TCHAR* Key, float Default) const
{
	const TArray<FString>* Found = Values.Find(Key);
	return Found && !Found->IsEmpty() ? FCString::Atof(*(*Found)[0]) : Default;
}

int32 FMT2EffectScriptGroup::Int(const TCHAR* Key, int32 Default) const
{
	const TArray<FString>* Found = Values.Find(Key);
	return Found && !Found->IsEmpty() ? FCString::Atoi(*(*Found)[0]) : Default;
}

FVector3f FMT2EffectScriptGroup::Vector(const TCHAR* Key) const
{
	const TArray<FString>* Found = Values.Find(Key);
	return Found && Found->Num() >= 3
		? FVector3f(FCString::Atof(*(*Found)[0]), FCString::Atof(*(*Found)[1]), FCString::Atof(*(*Found)[2])) : FVector3f::ZeroVector;
}

FString FMT2EffectScriptGroup::Text(const TCHAR* Key) const
{
	const TArray<FString>* Found = Values.Find(Key);
	return Found && !Found->IsEmpty() ? (*Found)[0] : FString();
}

namespace
{
	/** Words of one line; quoted ones may hold spaces, and # starts a comment. */
	TArray<FString> SplitLine(const FString& Line)
	{
		TArray<FString> Words;
		for (int32 Index = 0; Index < Line.Len();)
		{
			if (FChar::IsWhitespace(Line[Index])) { ++Index; continue; }
			if (Line[Index] == TCHAR('#')) { break; }
			const bool bQuoted = Line[Index] == TCHAR('"');
			const int32 Start = bQuoted ? ++Index : Index;
			while (Index < Line.Len() && (bQuoted ? Line[Index] != TCHAR('"') : !FChar::IsWhitespace(Line[Index]))) { ++Index; }
			Words.Add(Line.Mid(Start, Index - Start));
			if (bQuoted) { ++Index; }
		}
		return Words;
	}

	void ReadGroup(const TArray<FString>& Lines, int32& Index, FMT2EffectScriptGroup& Group)
	{
		while (Index < Lines.Num())
		{
			TArray<FString> Words = SplitLine(Lines[Index++]);
			if (Words.IsEmpty() || Words[0] == TEXT("{")) { continue; }
			if (Words[0] == TEXT("}")) { return; }
			const FString Key = Words[0].ToLower();
			if (Key == TEXT("group") && Words.Num() > 1)
			{
				FMT2EffectScriptGroup Child;
				Child.Name = Words[1].ToLower();
				ReadGroup(Lines, Index, Child);
				Group.Groups.Add(MoveTemp(Child));
			}
			else if (Key == TEXT("list") && Words.Num() > 1)
			{
				TArray<FString>& List = Group.Values.Add(Words[1].ToLower());
				while (Index < Lines.Num())
				{
					TArray<FString> Entry = SplitLine(Lines[Index++]);
					if (!Entry.IsEmpty() && Entry[0] == TEXT("}")) { break; }
					if (!Entry.IsEmpty() && Entry[0] != TEXT("{")) { List.Append(Entry); }
				}
			}
			else
			{
				Words.RemoveAt(0);
				Group.Values.Add(Key, MoveTemp(Words));
			}
		}
	}

	struct FMeshStream
	{
		const TArray<uint8>& Bytes;
		int64 Offset = 0;
		bool bValid = true;

		template <typename T>
		T Read()
		{
			T Value{};
			ReadArray(&Value, 1);
			return Value;
		}

		template <typename T>
		void ReadArray(T* Out, int64 Count)
		{
			const int64 Size = Count * static_cast<int64>(sizeof(T));
			bValid = bValid && Count >= 0 && Offset + Size <= Bytes.Num();
			if (!bValid || Size == 0) { return; }
			FMemory::Memcpy(Out, Bytes.GetData() + Offset, Size);
			Offset += Size;
		}
	};

	struct FMeshFrame
	{
		float Opacity = 1.0f;
		TArray<FVector3f> Vertices;
		TArray<int32> VertexIndices;
		TArray<FVector2f> Coordinates;
		TArray<int32> CoordinateIndices;
	};

	/** Turns indexed frames into one vertex list that every frame shares. */
	void BuildObject(const TArray<FMeshFrame>& Frames, FMT2EffectMeshObject& Out)
	{
		int32 CornerCount = 0;
		bool bSameCorners = true;
		for (const FMeshFrame& Frame : Frames)
		{
			CornerCount = FMath::Max(CornerCount, Frame.VertexIndices.Num() / 3 * 3);
			bSameCorners &= Frame.VertexIndices == Frames[0].VertexIndices && Frame.CoordinateIndices == Frames[0].CoordinateIndices;
			Out.FrameOpacity.Add(Frame.Opacity);
		}
		// Corners[i] is the corner whose place and coordinates vertex i takes.
		TArray<int32> Corners;
		TMap<TPair<int32, int32>, int32> Known;
		for (int32 Corner = 0; Corner < CornerCount; ++Corner)
		{
			int32 Vertex = Corners.Num();
			if (bSameCorners)
			{
				const TPair<int32, int32> Pair(Frames[0].VertexIndices[Corner], Frames[0].CoordinateIndices[Corner]);
				Vertex = Known.FindOrAdd(Pair, Vertex);
			}
			if (Vertex == Corners.Num()) { Corners.Add(Corner); }
			Out.Triangles.Add(Vertex);
		}
		Out.VertexCount = Corners.Num();
		bool bPositionsMove = false;
		bool bCoordinatesMove = false;
		for (int32 FrameIndex = 0; FrameIndex < Frames.Num(); ++FrameIndex)
		{
			const FMeshFrame& Frame = Frames[FrameIndex];
			for (int32 Vertex = 0; Vertex < Corners.Num(); ++Vertex)
			{
				const int32 Corner = Corners[Vertex];
				const int32 Place = Frame.VertexIndices.IsValidIndex(Corner) ? Frame.VertexIndices[Corner] : INDEX_NONE;
				const int32 Coordinate = Frame.CoordinateIndices.IsValidIndex(Corner) ? Frame.CoordinateIndices[Corner] : INDEX_NONE;
				// The original flips V while loading.
				const FVector2f Read = Frame.Coordinates.IsValidIndex(Coordinate) ? Frame.Coordinates[Coordinate] : FVector2f::ZeroVector;
				Out.Positions.Add(Frame.Vertices.IsValidIndex(Place) ? Frame.Vertices[Place] : FVector3f::ZeroVector);
				Out.Coordinates.Emplace(Read.X, -Read.Y);
				bPositionsMove |= !Out.Positions.Last().Equals(Out.Positions[Vertex], 0.01f);
				bCoordinatesMove |= !Out.Coordinates.Last().Equals(Out.Coordinates[Vertex], 0.0005f);
			}
		}
		if (!bPositionsMove) { Out.Positions.SetNum(Out.VertexCount); }
		if (!bCoordinatesMove) { Out.Coordinates.SetNum(Out.VertexCount); }
	}
}

bool MT2EffectSource::ReadScript(const FString& Filename, FMT2EffectScriptGroup& OutRoot)
{
	TArray<FString> Lines;
	if (!FFileHelper::LoadFileToStringArray(Lines, *Filename)) { return false; }
	int32 Index = 0;
	ReadGroup(Lines, Index, OutRoot);
	return true;
}

bool MT2EffectSource::ReadMesh(const FString& Filename, TArray<FMT2EffectMeshObject>& OutObjects, FString& OutError)
{
	TArray<uint8> Bytes;
	if (!FFileHelper::LoadFileToArray(Bytes, *Filename, FILEREAD_Silent) || Bytes.Num() < 19)
	{
		OutError = FString::Printf(TEXT("Effect mesh cannot be read: %s"), *Filename);
		return false;
	}
	FMeshStream Stream{Bytes};
	ANSICHAR Header[12] = {};
	Stream.ReadArray(Header, 11);
	const bool bChangingFrames = FCStringAnsi::Strncmp(Header, "MDEData002", 10) == 0;
	if (!bChangingFrames && FCStringAnsi::Strncmp(Header, "EffectData", 10) != 0)
	{
		OutError = FString::Printf(TEXT("Not an effect mesh: %s"), *Filename);
		return false;
	}
	const int32 ObjectCount = Stream.Read<int32>();
	const int32 FrameCount = Stream.Read<int32>();
	for (int32 ObjectIndex = 0; ObjectIndex < ObjectCount && Stream.bValid; ++ObjectIndex)
	{
		ANSICHAR ObjectName[33] = {};
		ANSICHAR TextureName[129] = {};
		Stream.ReadArray(ObjectName, 32);
		Stream.ReadArray(TextureName, 128);
		int32 VertexCount = 0;
		int32 IndexCount = 0;
		int32 CoordinateCount = 0;
		auto ReadCounts = [&]()
		{
			VertexCount = Stream.Read<int32>();
			IndexCount = Stream.Read<int32>();
			CoordinateCount = Stream.Read<int32>();
			const int64 Limit = Bytes.Num() / 4;
			Stream.bValid &= VertexCount >= 0 && IndexCount >= 0 && CoordinateCount >= 0
				&& VertexCount <= Limit && IndexCount <= Limit && CoordinateCount <= Limit;
		};
		if (!bChangingFrames) { ReadCounts(); }
		TArray<FMeshFrame> Frames;
		for (int32 FrameIndex = 0; FrameIndex < FrameCount && Stream.bValid; ++FrameIndex)
		{
			FMeshFrame& Frame = Frames.AddDefaulted_GetRef();
			if (bChangingFrames) { Stream.Read<uint8>(); }
			Frame.Opacity = Stream.Read<float>();
			if (bChangingFrames) { ReadCounts(); }
			if (!Stream.bValid) { break; }
			Frame.Vertices.SetNumUninitialized(VertexCount);
			Frame.VertexIndices.SetNumUninitialized(IndexCount);
			Frame.Coordinates.SetNumUninitialized(CoordinateCount);
			Frame.CoordinateIndices.SetNumUninitialized(IndexCount);
			Stream.ReadArray(Frame.Vertices.GetData(), VertexCount);
			Stream.ReadArray(Frame.VertexIndices.GetData(), IndexCount);
			Stream.ReadArray(Frame.Coordinates.GetData(), CoordinateCount);
			Stream.ReadArray(Frame.CoordinateIndices.GetData(), IndexCount);
		}
		if (!Stream.bValid || Frames.IsEmpty()) { break; }
		FMT2EffectMeshObject& Object = OutObjects.AddDefaulted_GetRef();
		Object.Texture = ANSI_TO_TCHAR(TextureName);
		BuildObject(Frames, Object);
	}
	if (!Stream.bValid || OutObjects.Num() != ObjectCount)
	{
		OutError = FString::Printf(TEXT("Effect mesh is damaged: %s"), *Filename);
		return false;
	}
	return true;
}
