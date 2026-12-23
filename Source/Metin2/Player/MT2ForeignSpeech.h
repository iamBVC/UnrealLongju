/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/


#pragma once

#include "CoreMinimal.h"
#include "Player/MT2PlayerTypes.h"

class AMT2PlayerState;

// The three kingdoms speak different languages: players of the others understand only some letters
// of what is said on the map. The language skills raise that share, and the Language Rings and game
// masters understand, and are understood, completely.
namespace MT2ForeignSpeech
{
	// Everybody understands this player.
	METIN2_API bool IsUnderstoodByAll(const AMT2PlayerState* Speaker);
	// Share of the letters that the listener understands, 100 for the own language.
	METIN2_API int32 GetUnderstoodPercent(const AMT2PlayerState* Listener, EMT2Empire SpeakerEmpire);
	METIN2_API FString Scramble(const FString& Text, EMT2Empire SpeakerEmpire, int32 UnderstoodPercent, FRandomStream& Random);
	// What the listener reads.
	METIN2_API FString Translate(const FString& Text, EMT2Empire SpeakerEmpire, const AMT2PlayerState* Listener);
}
