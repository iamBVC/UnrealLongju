/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "CoreMinimal.h"

class AMT2PlayerCharacter;
struct FMT2QuestMapDefinition;

/** Server-side travel of one player to a position on any imported map. */
namespace MT2PlayerTravel
{
	METIN2_API const FMT2QuestMapDefinition* FindCurrentMap(const AMT2PlayerCharacter& Player);
	// Ground-snapped. Fails without ground under the position.
	METIN2_API bool TeleportOnCurrentMap(AMT2PlayerCharacter& Player, const FVector2D& Position);
	// True once the player moved, or once the transfer to another map server has started.
	// OnFailed runs only when a started transfer is refused later.
	METIN2_API bool TravelTo(AMT2PlayerCharacter& Player, const FMT2QuestMapDefinition& Map,
		const FVector2D& Position, TFunction<void()> OnFailed = nullptr);
}
