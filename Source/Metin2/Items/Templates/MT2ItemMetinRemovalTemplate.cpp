/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "Items/Templates/MT2ItemMetinRemovalTemplate.h"

#include "Items/Templates/MT2ItemMetinStoneTemplate.h"

EMT2MetinSocketItemResult UMT2ItemMetinRemovalTemplate::PlanSocketAction(const FMT2ItemSlot& Target,
	const UMT2ItemTemplate& TargetTemplate, const UMT2ItemMetinStoneTemplate& BrokenStone,
	FMT2MetinSocketActionPlan& OutPlan) const
{
	if (RemovalMode == EMT2MetinRemovalMode::AllStones)
	{
		return Super::PlanSocketAction(Target, TargetTemplate, BrokenStone, OutPlan);
	}
	if (!HasMetinSockets(Target, TargetTemplate))
	{
		return EMT2MetinSocketItemResult::Incompatible;
	}

	const int32 Index = Target.GetMetinSockets().FindLastByPredicate(
		[&BrokenStone](const FMT2MetinSocket& Socket) { return IsRemovableStone(Socket, BrokenStone); });
	if (Index == INDEX_NONE)
	{
		return EMT2MetinSocketItemResult::NoRemovableStones;
	}
	OutPlan.Sockets = Target.GetMetinSockets();
	OutPlan.ReturnedStoneVnums = {GetSocketVnum(OutPlan.Sockets[Index])};
	OutPlan.Sockets[Index].Stone = nullptr;
	OutPlan.Sockets[Index].Value = 0;
	return EMT2MetinSocketItemResult::Success;
}

FText UMT2ItemMetinRemovalTemplate::GetConfirmationText(const FText& SourceName, const FText& TargetName) const
{
	if (RemovalMode == EMT2MetinRemovalMode::AllStones)
	{
		return Super::GetConfirmationText(SourceName, TargetName);
	}
	return FText::Format(NSLOCTEXT("MT2", "RemoveOneMetinStoneQuestion",
		"Use {0} on {1}? The last inserted stone will be returned and its socket reopened. The scroll is consumed."),
		SourceName, TargetName);
}
