/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "Items/MT2ItemPersistence.h"

#include "Core/MT2VnumRegistrySubsystem.h"
#include "Dom/JsonObject.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Items/MT2AccessorySocketRules.h"
#include "Items/MT2ItemUtils.h"
#include "Items/Templates/MT2ItemAutoRecoveryTemplate.h"
#include "Items/Templates/MT2ItemDragonSoulTemplate.h"
#include "Items/Templates/MT2ItemFishTemplate.h"
#include "Items/Templates/MT2ItemMetinStoneTemplate.h"
#include "Items/Templates/MT2ItemPickTemplate.h"
#include "Items/Templates/MT2ItemRodTemplate.h"
#include "Items/Templates/MT2ItemSkillBookTemplate.h"

TSharedRef<FJsonObject> MT2ItemPersistence::ToJson(const UObject* Context, const FMT2ItemSlot& Source, int32 Container, int32 SlotIndex)
{
	TSharedRef<FJsonObject> Item = MakeShared<FJsonObject>();
	Item->SetNumberField(TEXT("container"), Container);
	Item->SetNumberField(TEXT("slot"), SlotIndex);
	Item->SetNumberField(TEXT("vnum"), Source.Vnum);
	Item->SetNumberField(TEXT("count"), Source.Count);
	Item->SetNumberField(TEXT("realtime_expires_at"), static_cast<double>(Source.RealtimeExpiresAt));
	const UMT2ItemTemplate* Template = MT2ItemUtils::ResolveTemplate(Context, Source.Vnum);
	const bool bFishingSockets = Template && (Template->IsA<UMT2ItemRodTemplate>() || Template->IsA<UMT2ItemFishTemplate>() || Template->IsA<UMT2ItemPickTemplate>());
	const bool bNumericSockets = MT2ItemUtils::UsesNumericSockets(Template);
	const bool bAccessory = MT2AccessorySockets::IsAccessory(Template);
	auto Accessory = MT2AccessorySockets::Normalize(Source.GetAccessorySockets());
	// Legacy persistence stores whole seconds: never grant a fresh fraction on reload.
	if (Accessory.WearFraction > 0 && Accessory.RemainingSeconds > 0) { --Accessory.RemainingSeconds; }
	// Legacy unique items: socket 2 counts the minutes left, socket 1 the seconds left of the first.
	const bool bWearTimed = MT2ItemUtils::GetWearDuration(Template) > 0;
	const bool bDragonSoul = Template && Template->IsA<UMT2ItemDragonSoulTemplate>();
	const int32 WearSeconds = !bWearTimed ? 0 : FMath::CeilToInt32(Source.RemainingWearSeconds);
	for (int32 SocketIndex = 0; SocketIndex < 3; ++SocketIndex)
	{
		int32 StoredSocket = 0;
		if (bDragonSoul)
		{
			// Zero is a stone without time left. It stays usable for refining and charging.
			StoredSocket = SocketIndex != 0 ? 0 : FMath::CeilToInt32(Source.RemainingWearSeconds);
		}
		else if (bWearTimed)
		{
			const int32 Minutes = (WearSeconds + 59) / 60;
			StoredSocket = SocketIndex == 2 ? Minutes
				: SocketIndex == 1 && Minutes > 0 ? WearSeconds - (Minutes - 1) * 60 : 0;
		}
		else if (bNumericSockets)
		{
			StoredSocket = MT2ItemUtils::GetNumericSocket(Source, SocketIndex);
		}
		else if (bAccessory)
		{
			StoredSocket = SocketIndex == 0 ? Accessory.CurrentGrade : SocketIndex == 1 ? Accessory.MaximumGrade : Accessory.RemainingSeconds;
		}
		else if (bFishingSockets)
		{
			StoredSocket = MT2ItemUtils::GetNumericSocket(Source, SocketIndex);
		}
		else if (Source.GetAutoRecoveryState().MaximumAmount > 0)
		{
			StoredSocket = SocketIndex == 0
				? (Source.GetAutoRecoveryState().bActive ? 1 : 0)
				: SocketIndex == 1
				? Source.GetAutoRecoveryState().MaximumAmount -
					Source.GetAutoRecoveryState().RemainingAmount
				: Source.GetAutoRecoveryState().MaximumAmount;
		}
		else if (SocketIndex == 0)
		{
			StoredSocket = Source.GetSkillVnum();
		}
		if (!bNumericSockets && !bAccessory && !bFishingSockets && StoredSocket == 0 &&
			Source.GetMetinSockets().IsValidIndex(SocketIndex))
		{
			const FMT2MetinSocket& Socket =
				Source.GetMetinSockets()[SocketIndex];
			const UMT2ItemMetinStoneTemplate* Stone =
				Socket.Stone.GetDefaultObject();
			StoredSocket = Stone ? Stone->Vnum
				: (Socket.Type == EMT2MetinSocketType::Gold ? 2 : 1);
			if (Stone && Socket.Type == EMT2MetinSocketType::Gold)
			{
				StoredSocket = -StoredSocket;
			}
		}
		Item->SetNumberField(
			FString::Printf(TEXT("socket_%d"), SocketIndex),
			StoredSocket);
	}
	int32 NormalIndex = 0;
	int32 RareIndex = 0;
	for (const FMT2ItemBonus& Bonus : Source.GetBonuses())
	{
		// Typed zero bonuses still occupy legacy slots and must survive saves.
		if (Bonus.Type == EMT2ItemBonusType::None) continue;
		const bool bRare = Bonus.Kind == EMT2ItemBonusKind::Rare;
		int32& BonusIndex = bRare ? RareIndex : NormalIndex;
		const int32 Limit = bRare ? 2 : 5;
		if (BonusIndex >= Limit) continue;
		const FString Prefix = bRare ? TEXT("rare_bonus") : TEXT("bonus");
		Item->SetNumberField(
			FString::Printf(TEXT("%s_type_%d"), *Prefix, BonusIndex),
			Bonus.GetTypeId());
		Item->SetNumberField(FString::Printf(TEXT("%s_value_%d"), *Prefix, BonusIndex), Bonus.Value);
		++BonusIndex;
	}
	return Item;
}

FMT2ItemSlot MT2ItemPersistence::FromJson(const UObject* Context, const FJsonObject& Item)
{
	auto ReadInteger = [&Item](const TCHAR* Field, int32 Default = 0)
	{
		double Value = Default;
		return Item.TryGetNumberField(Field, Value) ? FMath::RoundToInt(Value) : Default;
	};
	FMT2ItemSlot Slot;
	Slot.Vnum = ReadInteger(TEXT("vnum"));
	Slot.Count = ReadInteger(TEXT("count"));
	double ItemExpiry = 0;
	if (Item.TryGetNumberField(TEXT("realtime_expires_at"), ItemExpiry) && FMath::IsFinite(ItemExpiry) &&
		ItemExpiry > 0 && ItemExpiry <= 9007199254740991.0) Slot.RealtimeExpiresAt = static_cast<int64>(ItemExpiry);
	UGameInstance* GameInstance = Context && Context->GetWorld() ? Context->GetWorld()->GetGameInstance() : nullptr;
	UMT2VnumRegistrySubsystem* Registry = GameInstance
		? GameInstance->GetSubsystem<UMT2VnumRegistrySubsystem>() : nullptr;
	const TSubclassOf<UMT2ItemTemplate> ItemTemplateClass = Registry
		? Registry->ResolveItemTemplateClass(Slot.Vnum) : nullptr;
	const UMT2ItemTemplate* ItemTemplate = ItemTemplateClass.GetDefaultObject();
	Slot.Template = ItemTemplateClass;
	MT2ItemUtils::NormalizeNumericSockets(Slot, ItemTemplate);
	if (ItemTemplate && ItemTemplate->IsA<UMT2ItemDragonSoulTemplate>())
	{
		Slot.RemainingWearSeconds = FMath::Max(ReadInteger(TEXT("socket_0")), 0);
	}
	else if (MT2ItemUtils::GetWearDuration(ItemTemplate) > 0)
	{
		// Zero minutes: saved before items wore out, so RestoreItems starts the full duration.
		if (const int32 Minutes = ReadInteger(TEXT("socket_2")); Minutes > 0)
		{
			const int32 Seconds = ReadInteger(TEXT("socket_1"));
			Slot.RemainingWearSeconds = (Minutes - 1) * 60.0 + (Seconds > 0 ? FMath::Min(Seconds, 60) : 60);
		}
	}
	else if (MT2AccessorySockets::IsAccessory(ItemTemplate))
	{
		Slot.EditAccessorySockets().CurrentGrade = ReadInteger(TEXT("socket_0"));
		Slot.EditAccessorySockets().MaximumGrade = ReadInteger(TEXT("socket_1"));
		Slot.EditAccessorySockets().RemainingSeconds = ReadInteger(TEXT("socket_2"));
		Slot.EditAccessorySockets() = MT2AccessorySockets::Advance(Slot.GetAccessorySockets(), 0);
	}
	else if (Cast<UMT2ItemSkillBookTemplate>(ItemTemplate))
	{
		Slot.SetSkillVnum(ReadInteger(TEXT("socket_0")));
		ItemTemplate->InitializeGeneratedInstance(Slot);
	}
	else if (const UMT2ItemAutoRecoveryTemplate* AutoRecovery =
		Cast<UMT2ItemAutoRecoveryTemplate>(ItemTemplate))
	{
		Slot.EditAutoRecoveryState().MaximumAmount = ReadInteger(TEXT("socket_2"), AutoRecovery->RecoveryCapacity);
		if (Slot.GetAutoRecoveryState().MaximumAmount <= 0)
		{
			Slot.EditAutoRecoveryState().MaximumAmount = AutoRecovery->RecoveryCapacity;
		}
		Slot.EditAutoRecoveryState().RemainingAmount = FMath::Clamp(
			Slot.GetAutoRecoveryState().MaximumAmount - ReadInteger(TEXT("socket_1")),
			0, Slot.GetAutoRecoveryState().MaximumAmount);
		Slot.EditAutoRecoveryState().bActive = ReadInteger(TEXT("socket_0")) != 0 &&
			Slot.GetAutoRecoveryState().RemainingAmount > 0;
	}
	else if (ItemTemplate && (ItemTemplate->IsA<UMT2ItemRodTemplate>() || ItemTemplate->IsA<UMT2ItemFishTemplate>() || ItemTemplate->IsA<UMT2ItemPickTemplate>()))
	{
		for (int32 Index = 0; Index < 3; ++Index) { MT2ItemUtils::SetNumericSocket(Slot, Index, ReadInteger(*FString::Printf(TEXT("socket_%d"), Index))); }
	}
	else if (MT2ItemUtils::UsesNumericSockets(ItemTemplate))
	{
		for (int32 Index = 0; Index < 3; ++Index)
			MT2ItemUtils::SetNumericSocket(Slot, Index, ReadInteger(*FString::Printf(TEXT("socket_%d"), Index)));
	}
	else for (int32 SocketIndex = 0; SocketIndex < 3; ++SocketIndex)
	{
		const int32 Stored =
			ReadInteger(*FString::Printf(TEXT("socket_%d"), SocketIndex));
		if (Stored == 0)
		{
			continue;
		}
		FMT2MetinSocket& Socket = Slot.EditMetinSockets().AddDefaulted_GetRef();
		Socket.Type = (Stored < 0 || Stored == 2)
			? EMT2MetinSocketType::Gold : EMT2MetinSocketType::Silver;
		const int32 StoneVnum = FMath::Abs(Stored);
		if (StoneVnum > 2 && Registry)
		{
			const TSubclassOf<UMT2ItemTemplate> TemplateClass =
				Registry->ResolveItemTemplateClass(StoneVnum);
			if (TemplateClass && TemplateClass->IsChildOf(
				UMT2ItemMetinStoneTemplate::StaticClass()))
			{
				Socket.Stone =
					TSubclassOf<UMT2ItemMetinStoneTemplate>(TemplateClass.Get());
				const UMT2ItemMetinStoneTemplate* Stone =
					Socket.Stone.GetDefaultObject();
				if (Stored > 0 && Stone && Stone->MetinSubType == EMT2MetinSubType::Gold)
				{
					Socket.Type = EMT2MetinSocketType::Gold;
				}
			}
		}
	}
	for (int32 BonusIndex = 0; BonusIndex < 5; ++BonusIndex)
	{
		FMT2ItemBonus Bonus;
		Bonus.Type = static_cast<EMT2ItemBonusType>(FMath::Clamp(
			ReadInteger(*FString::Printf(TEXT("bonus_type_%d"), BonusIndex)), 0, 91));
		Bonus.Value = ReadInteger(*FString::Printf(TEXT("bonus_value_%d"), BonusIndex));
		if (Bonus.Type != EMT2ItemBonusType::None) Slot.EditBonuses().Add(Bonus);
	}
	for (int32 BonusIndex = 0; BonusIndex < 2; ++BonusIndex)
	{
		FMT2ItemBonus Bonus;
		Bonus.Type = static_cast<EMT2ItemBonusType>(FMath::Clamp(
			ReadInteger(*FString::Printf(TEXT("rare_bonus_type_%d"), BonusIndex)), 0, 91));
		Bonus.Value = ReadInteger(*FString::Printf(TEXT("rare_bonus_value_%d"), BonusIndex));
		Bonus.Kind = EMT2ItemBonusKind::Rare;
		if (Bonus.Type != EMT2ItemBonusType::None) Slot.EditBonuses().Add(Bonus);
	}
	return Slot;
}
