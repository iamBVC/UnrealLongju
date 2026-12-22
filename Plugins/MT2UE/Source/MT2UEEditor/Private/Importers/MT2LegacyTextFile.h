/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once
#include "CoreMinimal.h"
#include "Misc/FileHelper.h"

// Legacy server tables hold Korean names in CP949. FFileHelper reads files without a BOM as UTF-8, and a
// CP949 name ending in a UTF-8 lead byte then swallows the tab after it, merging two columns. Text that is
// not valid UTF-8 is widened byte by byte instead, so columns survive and names compare by their raw bytes.
inline bool LoadMT2LegacyTextFile(FString& OutText, const FString& Path)
{
	TArray<uint8> Bytes;
	if (!FFileHelper::LoadFileToArray(Bytes, *Path))
	{
		return false;
	}
	const bool bHasBom = Bytes.Num() >= 2 && ((Bytes[0] == 0xFF && Bytes[1] == 0xFE) || (Bytes[0] == 0xFE && Bytes[1] == 0xFF) ||
		(Bytes.Num() >= 3 && Bytes[0] == 0xEF && Bytes[1] == 0xBB && Bytes[2] == 0xBF));
	if (!bHasBom && !Bytes.IsEmpty())
	{
		const FUTF8ToTCHAR Decoded(reinterpret_cast<const ANSICHAR*>(Bytes.GetData()), Bytes.Num());
		const FTCHARToUTF8 Encoded(Decoded.Get(), Decoded.Length());
		if (Encoded.Length() != Bytes.Num() || FMemory::Memcmp(Encoded.Get(), Bytes.GetData(), Bytes.Num()) != 0)
		{
			OutText.Reset(Bytes.Num());
			for (const uint8 Byte : Bytes) OutText.AppendChar(static_cast<TCHAR>(Byte));
			return true;
		}
	}
	return FFileHelper::LoadFileToString(OutText, *Path);
}
