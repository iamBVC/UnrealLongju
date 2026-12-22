/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "Items/Templates/MT2ItemMetinSocketActionTemplate.h"

#include "Items/MT2AccessorySocketRules.h"
#include "Items/Templates/MT2ItemArmorTemplate.h"
#include "Items/Templates/MT2ItemCostumeTemplate.h"
#include "Items/Templates/MT2ItemMetinStoneTemplate.h"
#include "Items/Templates/MT2ItemWeaponTemplate.h"

EMT2MetinSocketItemResult UMT2ItemMetinSocketActionTemplate::PlanSocketAction(const FMT2ItemSlot&,
	const UMT2ItemTemplate&, const UMT2ItemMetinStoneTemplate&, FMT2MetinSocketActionPlan&) const
{
	return EMT2MetinSocketItemResult::Incompatible;
}

FText UMT2ItemMetinSocketActionTemplate::GetConfirmationText(const FText&, const FText&) const
{
	return FText::GetEmpty();
}

bool UMT2ItemMetinSocketActionTemplate::HasMetinSockets(
	const FMT2ItemSlot& Target, const UMT2ItemTemplate& TargetTemplate)
{
	return (TargetTemplate.IsA<UMT2ItemWeaponTemplate>() || TargetTemplate.IsA<UMT2ItemArmorTemplate>()) &&
		!TargetTemplate.IsA<UMT2ItemCostumeTemplate>() &&
		!MT2AccessorySockets::IsAccessory(&TargetTemplate) && !Target.GetMetinSockets().IsEmpty();
}

int32 UMT2ItemMetinSocketActionTemplate::GetSocketVnum(const FMT2MetinSocket& Socket)
{
	const UMT2ItemMetinStoneTemplate* Stone = Socket.Stone.GetDefaultObject();
	return Stone ? Stone->Vnum : Socket.Value;
}

bool UMT2ItemMetinSocketActionTemplate::IsRemovableStone(
	const FMT2MetinSocket& Socket, const UMT2ItemMetinStoneTemplate& BrokenStone)
{
	// Legacy socket values 0..2 describe an absent, silver or gold socket rather than a stone.
	const int32 SocketVnum = GetSocketVnum(Socket);
	return SocketVnum > 2 && SocketVnum != BrokenStone.Vnum;
}
