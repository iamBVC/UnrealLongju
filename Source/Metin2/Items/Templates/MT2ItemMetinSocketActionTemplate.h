/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "Items/Templates/MT2ItemUseTemplate.h"
#include "Items/Types/MT2ItemActionResults.h"
#include "MT2ItemMetinSocketActionTemplate.generated.h"

class UMT2ItemMetinStoneTemplate;

/** Outcome planned by a socket item. Inventory delivers the stones, then commits the sockets. */
struct FMT2MetinSocketActionPlan
{
	TArray<FMT2MetinSocket> Sockets;
	TArray<int32> ReturnedStoneVnums;
};

/** Shared contract for items used on a weapon or armor to change its Metin sockets. */
UCLASS(Abstract, Blueprintable)
class METIN2_API UMT2ItemMetinSocketActionTemplate : public UMT2ItemUseTemplate
{
	GENERATED_BODY()

public:
	// Reads the target and fills OutPlan only on Success. Any other result consumes nothing.
	virtual EMT2MetinSocketItemResult PlanSocketAction(const FMT2ItemSlot& Target,
		const UMT2ItemTemplate& TargetTemplate, const UMT2ItemMetinStoneTemplate& BrokenStone,
		FMT2MetinSocketActionPlan& OutPlan) const;

	virtual FText GetConfirmationText(const FText& SourceName, const FText& TargetName) const;

protected:
	// Weapons and non-accessory armor. Accessories keep wear data in their legacy sockets.
	static bool HasMetinSockets(const FMT2ItemSlot& Target, const UMT2ItemTemplate& TargetTemplate);
	// Mounted stone, or the legacy numeric payload when its definition is unavailable.
	static int32 GetSocketVnum(const FMT2MetinSocket& Socket);
	static bool IsRemovableStone(const FMT2MetinSocket& Socket, const UMT2ItemMetinStoneTemplate& BrokenStone);
};
