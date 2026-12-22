/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "Items/Templates/MT2ItemUseCleanSocketTemplate.h"

#include "Items/Templates/MT2ItemMetinStoneTemplate.h"

EMT2MetinSocketItemResult UMT2ItemUseCleanSocketTemplate::PlanSocketAction(const FMT2ItemSlot& Target,
	const UMT2ItemTemplate& TargetTemplate, const UMT2ItemMetinStoneTemplate& BrokenStone,
	FMT2MetinSocketActionPlan& OutPlan) const
{
	if (!HasMetinSockets(Target, TargetTemplate))
	{
		return EMT2MetinSocketItemResult::Incompatible;
	}

	TArray<FMT2MetinSocket> Sockets = Target.GetMetinSockets();
	int32 WriteIndex = 0;
	for (int32 ReadIndex = 0; ReadIndex < Sockets.Num(); ++ReadIndex)
	{
		if (GetSocketVnum(Sockets[ReadIndex]) == BrokenStone.Vnum)
		{
			continue;
		}
		// Socket grade belongs to its physical slot, so only the contents move. Open sockets
		// keep their place in the order, as in the original server.
		const TSubclassOf<UMT2ItemMetinStoneTemplate> Stone = Sockets[ReadIndex].Stone;
		const int32 Value = Sockets[ReadIndex].Value;
		Sockets[WriteIndex].Stone = Stone;
		Sockets[WriteIndex].Value = Value;
		++WriteIndex;
	}
	if (WriteIndex == Sockets.Num())
	{
		return EMT2MetinSocketItemResult::NoBrokenSockets;
	}
	for (; WriteIndex < Sockets.Num(); ++WriteIndex)
	{
		Sockets[WriteIndex].Stone = nullptr;
		Sockets[WriteIndex].Value = 0;
	}
	OutPlan.Sockets = MoveTemp(Sockets);
	OutPlan.ReturnedStoneVnums.Reset();
	return EMT2MetinSocketItemResult::Success;
}

FText UMT2ItemUseCleanSocketTemplate::GetConfirmationText(const FText& SourceName, const FText& TargetName) const
{
	return FText::Format(NSLOCTEXT("MT2", "CleanMetinSocketsQuestion",
		"Use {0} on {1}? Broken sockets will be removed, and existing stones preserved. The cleaner is consumed."),
		SourceName, TargetName);
}
