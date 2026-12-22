/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "CoreMinimal.h"
#include "Items/MT2ItemTypes.h"
#include "MT2PrivateShopTypes.generated.h"

class AMT2PlayerCharacter;

// One article of a private shop: a whole stack for one price.
USTRUCT(BlueprintType)
struct METIN2_API FMT2PrivateShopEntry
{
	GENERATED_BODY()

	// Upper left cell of the shop window.
	UPROPERTY(BlueprintReadOnly, Category = "Private Shop") int32 Cell = INDEX_NONE;
	// Where the shopkeeper carries it. Visitors do not get to know this.
	UPROPERTY(BlueprintReadOnly, Category = "Private Shop") int32 InventorySlot = INDEX_NONE;
	UPROPERTY(BlueprintReadOnly, Category = "Private Shop") int64 Price = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Private Shop") FMT2ItemSlot Item;
};

// What one player sees in the shop window: their own shop or the one they are visiting.
USTRUCT(BlueprintType)
struct METIN2_API FMT2PrivateShopView
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Private Shop") TObjectPtr<AMT2PlayerCharacter> Keeper;
	UPROPERTY(BlueprintReadOnly, Category = "Private Shop") TArray<FMT2PrivateShopEntry> Entries;
};

// Price per piece that the Silk Bundle remembers.
USTRUCT(BlueprintType)
struct METIN2_API FMT2PrivateShopPrice
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Private Shop") int32 Vnum = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Private Shop") int64 Price = 0;
};
