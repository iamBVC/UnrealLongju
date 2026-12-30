/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "CoreMinimal.h"
#include "Items/MT2ItemTypes.h"

class FJsonObject;

// One item as it is saved, for the bag, the equipment, the Dragon Souls and the storeroom.
namespace MT2ItemPersistence
{
	TSharedRef<FJsonObject> ToJson(const UObject* Context, const FMT2ItemSlot& Source, int32 Container, int32 SlotIndex);
	FMT2ItemSlot FromJson(const UObject* Context, const FJsonObject& Item);
}
