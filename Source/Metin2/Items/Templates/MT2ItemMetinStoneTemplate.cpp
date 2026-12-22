/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "Items/Templates/MT2ItemMetinStoneTemplate.h"

#include "Items/Templates/MT2ItemArmorTemplate.h"
#include "Items/Templates/MT2ItemWeaponTemplate.h"

bool UMT2ItemMetinStoneTemplate::ConflictsWith(const UMT2ItemMetinStoneTemplate& Other) const
{
	if (!ConflictFamily.IsNull() && !Other.ConflictFamily.IsNull()) return ConflictFamily == Other.ConflictFamily;
	return (!bTypedItemReferences || !Other.bTypedItemReferences) && StoneCategory == Other.StoneCategory;
}

EMT2MetinSocketApplyResult UMT2ItemMetinStoneTemplate::AttachToEquipment(FMT2ItemSlot& StagedTarget,
	const UMT2ItemTemplate& TargetTemplate, const UMT2ItemMetinStoneTemplate& BrokenStone) const
{
	// CHARACTER::UseItemEx, ITEM_METIN: armor needs the body flag on both items, weapons need the
	// weapon flag on the stone, and every other target is rejected.
	const UMT2ItemArmorTemplate* Armor = Cast<UMT2ItemArmorTemplate>(&TargetTemplate);
	const UMT2ItemWeaponTemplate* Weapon = Cast<UMT2ItemWeaponTemplate>(&TargetTemplate);
	const int32 BodyFlag = 1 << static_cast<int32>(EMT2ItemWearFlag::Body);
	const int32 WeaponFlag = 1 << static_cast<int32>(EMT2ItemWearFlag::Weapon);
	if (!(Armor && (CompatibleWearFlags & Armor->WearFlags & BodyFlag) != 0) &&
		!(Weapon && (CompatibleWearFlags & WeaponFlag) != 0))
	{
		return EMT2MetinSocketApplyResult::Incompatible;
	}

	TArray<FMT2MetinSocket>& Sockets = StagedTarget.EditMetinSockets();
	if (Sockets.IsEmpty())
	{
		// Older saves may lack the sockets authored on the equipment.
		const UMT2ItemEquipmentTemplate* Equipment = CastChecked<UMT2ItemEquipmentTemplate>(&TargetTemplate);
		Sockets = Equipment->MakeInstanceData().GetMetinSockets();
		if (Sockets.IsEmpty())
		{
			const int32 SilverCount = FMath::Clamp(Equipment->DefaultSilverSocketCount, 0, 3);
			const int32 GoldCount = FMath::Clamp(Equipment->DefaultGoldSocketCount, 0, 3 - SilverCount);
			for (int32 Index = 0; Index < SilverCount + GoldCount; ++Index)
			{
				Sockets.AddDefaulted_GetRef().Type = Index < SilverCount
					? EMT2MetinSocketType::Silver : EMT2MetinSocketType::Gold;
			}
		}
	}

	for (const FMT2MetinSocket& Socket : Sockets)
	{
		const UMT2ItemMetinStoneTemplate* Existing = Socket.Stone.GetDefaultObject();
		if (Existing && Existing->Vnum != BrokenStone.Vnum && Existing->ConflictsWith(*this))
		{
			return EMT2MetinSocketApplyResult::DuplicateStone;
		}
	}
	// A numeric payload above the socket markers is a stone whose definition is unavailable.
	FMT2MetinSocket* OpenSocket = Sockets.FindByPredicate([this](const FMT2MetinSocket& Socket)
	{
		const int32 SocketGrade = Socket.Type == EMT2MetinSocketType::Gold ? 2 : 1;
		return !Socket.Stone && Socket.Value <= 2 && SocketGrade >= static_cast<int32>(RequiredSocketGrade);
	});
	if (!OpenSocket)
	{
		return EMT2MetinSocketApplyResult::NoSocket;
	}

	const bool bSucceeded = FMath::FRand() * 100.0f < AttachmentSuccessPercent;
	OpenSocket->Stone = bSucceeded ? GetClass() : BrokenStone.GetClass();
	OpenSocket->Value = 0;
	return bSucceeded ? EMT2MetinSocketApplyResult::Success : EMT2MetinSocketApplyResult::Failed;
}
