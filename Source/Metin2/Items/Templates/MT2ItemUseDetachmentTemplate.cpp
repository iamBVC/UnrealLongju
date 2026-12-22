/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "Items/Templates/MT2ItemUseDetachmentTemplate.h"

#include "Items/Templates/MT2ItemMetinStoneTemplate.h"

EMT2MetinSocketItemResult UMT2ItemUseDetachmentTemplate::PlanSocketAction(const FMT2ItemSlot& Target,
	const UMT2ItemTemplate& TargetTemplate, const UMT2ItemMetinStoneTemplate& BrokenStone,
	FMT2MetinSocketActionPlan& OutPlan) const
{
	if (!HasMetinSockets(Target, TargetTemplate) ||
		!TargetTemplate.HasItemFlag(1 << static_cast<int32>(EMT2ItemFlag::Refineable)))
	{
		return EMT2MetinSocketItemResult::Incompatible;
	}

	FMT2MetinSocketActionPlan Plan;
	Plan.Sockets = Target.GetMetinSockets();
	for (FMT2MetinSocket& Socket : Plan.Sockets)
	{
		if (IsRemovableStone(Socket, BrokenStone))
		{
			Plan.ReturnedStoneVnums.Add(GetSocketVnum(Socket));
			Socket.Stone = BrokenStone.GetClass();
			Socket.Value = 0;
		}
	}
	if (Plan.ReturnedStoneVnums.IsEmpty())
	{
		return EMT2MetinSocketItemResult::NoRemovableStones;
	}
	OutPlan = MoveTemp(Plan);
	return EMT2MetinSocketItemResult::Success;
}

FText UMT2ItemUseDetachmentTemplate::GetConfirmationText(const FText& SourceName, const FText& TargetName) const
{
	return FText::Format(NSLOCTEXT("MT2", "RemoveAllMetinStonesQuestion",
		"Use {0} on {1}? All inserted stones will be returned, but their sockets will be broken. The scroll is consumed."),
		SourceName, TargetName);
}
