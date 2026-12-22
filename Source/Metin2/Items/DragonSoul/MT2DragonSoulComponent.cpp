/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "Items/DragonSoul/MT2DragonSoulComponent.h"

#include "Characters/MT2PlayerCharacter.h"
#include "Components/MT2HealthComponent.h"
#include "Components/MT2StatusEffectComponent.h"
#include "Config/MT2GameplaySettings.h"
#include "Engine/World.h"
#include "Items/DragonSoul/MT2DragonSoulSettings.h"
#include "Items/MT2InventoryComponent.h"
#include "Items/MT2ItemUtils.h"
#include "Items/MT2WorldItem.h"
#include "Items/Templates/MT2ItemDragonSoulTemplate.h"
#include "Items/Templates/MT2ItemExtractDragonHeartTemplate.h"
#include "Items/Templates/MT2ItemExtractDragonSoulTemplate.h"
#include "Items/Templates/MT2ItemMaterialDragonSoulRefineBlessedTemplate.h"
#include "Items/Templates/MT2ItemMaterialDragonSoulRefineHolyTemplate.h"
#include "Items/Templates/MT2ItemMaterialDragonSoulRefineNormalTemplate.h"
#include "Items/Templates/MT2ItemUseTimeChargeFixedTemplate.h"
#include "Items/Templates/MT2ItemUseTimeChargePercentTemplate.h"
#include "Net/UnrealNetwork.h"
#include "Player/MT2PlayerController.h"
#include "Player/MT2PlayerState.h"
#include "TimerManager.h"
#include "Trade/MT2TradeComponent.h"

namespace
{
	constexpr double MaximumSettleInterval = 60.0;
	// Below this a stone counts as used up; timers never fire exactly on time.
	constexpr double UsedUpSeconds = 0.01;

	EMT2BuiltinAffect GetSetAffect(int32 Set)
	{
		return Set == 0 ? EMT2BuiltinAffect::DragonSoulDeck0 : EMT2BuiltinAffect::DragonSoulDeck1;
	}

	// The original compares a percentage with an inclusive random number.
	bool RollPercent(float Chance)
	{
		return FMath::FRand() * 100.0f <= Chance;
	}

	template <typename T, typename WeightType>
	int32 PickWeighted(const TArray<T>& Entries, WeightType&& GetWeight)
	{
		float Total = 0.0f;
		for (const T& Entry : Entries) { Total += FMath::Max(GetWeight(Entry), 0.0f); }
		float Roll = FMath::FRand() * Total;
		int32 Picked = INDEX_NONE;
		for (int32 Index = 0; Index < Entries.Num(); ++Index)
		{
			const float Weight = GetWeight(Entries[Index]);
			if (Weight <= 0.0f) { continue; }
			Picked = Index;
			Roll -= Weight;
			if (Roll < 0.0f) { break; }
		}
		return Picked;
	}
}

UMT2DragonSoulComponent::UMT2DragonSoulComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
	Sets.SetNum(SetCount * SlotsPerSet);
}

void UMT2DragonSoulComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(UMT2DragonSoulComponent, Bag, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UMT2DragonSoulComponent, Sets, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UMT2DragonSoulComponent, ActiveSet, COND_OwnerOnly);
}

void UMT2DragonSoulComponent::BeginPlay()
{
	Super::BeginPlay();
	if (GetOwner()->HasAuthority() && GetEffects())
	{
		GetEffects()->OnStatusEffectsChanged.AddUniqueDynamic(this, &UMT2DragonSoulComponent::HandleStatusEffectsChanged);
		HandleStatusEffectsChanged();
	}
}

void UMT2DragonSoulComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (GetWorld()) { GetWorld()->GetTimerManager().ClearTimer(WearTimer); }
	Super::EndPlay(EndPlayReason);
}

AMT2PlayerCharacter* UMT2DragonSoulComponent::GetPlayer() const
{
	return Cast<AMT2PlayerCharacter>(GetOwner());
}

UMT2InventoryComponent* UMT2DragonSoulComponent::GetInventory() const
{
	return GetPlayer() ? GetPlayer()->GetInventoryComponent() : nullptr;
}

UMT2StatusEffectComponent* UMT2DragonSoulComponent::GetEffects() const
{
	return GetPlayer() ? GetPlayer()->GetStatusEffectComponent() : nullptr;
}

const UMT2ItemDragonSoulTemplate* UMT2DragonSoulComponent::ResolveStone(int32 Vnum) const
{
	return Cast<UMT2ItemDragonSoulTemplate>(MT2ItemUtils::ResolveTemplate(this, Vnum));
}

template <typename T>
const T* UMT2DragonSoulComponent::GetInventoryTemplate(int32 InventorySlot) const
{
	return GetInventory() ? Cast<T>(GetInventory()->GetTemplateAtSlot(InventorySlot)) : nullptr;
}

FMT2ItemSlot* UMT2DragonSoulComponent::EditStone(int32 Slot)
{
	return const_cast<FMT2ItemSlot*>(FindStone(Slot));
}

const FMT2ItemSlot* UMT2DragonSoulComponent::FindStone(int32 Slot) const
{
	if (IsBagSlot(Slot))
	{
		const FMT2DragonSoulStone* Stone = Bag.FindByPredicate(
			[Cell = Slot - BagSlotBase](const FMT2DragonSoulStone& Entry) { return Entry.Cell == Cell; });
		return Stone ? &Stone->Item : nullptr;
	}
	const int32 Index = Slot - SetSlotBase;
	return IsSetSlot(Slot) && Sets.IsValidIndex(Index) && !Sets[Index].IsEmpty() ? &Sets[Index] : nullptr;
}

double UMT2DragonSoulComponent::GetRemainingSeconds(int32 Slot) const
{
	const FMT2ItemSlot* Stone = FindStone(Slot);
	if (!Stone) { return 0.0; }
	const bool bWearing = IsSetSlot(Slot) && (Slot - SetSlotBase) / SlotsPerSet == ActiveSet && GetWorld();
	const double Elapsed = bWearing ? FMath::Max(GetWorld()->GetTimeSeconds() - WearUpdatedAt, 0.0) : 0.0;
	const double Remaining = Stone->RemainingWearSeconds - Elapsed;
	return Remaining > UsedUpSeconds ? Remaining : 0.0;
}

FMT2ItemSlot UMT2DragonSoulComponent::GetStone(int32 Slot) const
{
	const FMT2ItemSlot* Stone = FindStone(Slot);
	FMT2ItemSlot Result = Stone ? *Stone : FMT2ItemSlot();
	Result.RemainingWearSeconds = GetRemainingSeconds(Slot);
	return Result;
}

bool UMT2DragonSoulComponent::IsQualified() const
{
	return GetEffects() && GetEffects()->HasEffectType(FMT2AffectIdentifier::FromBuiltin(EMT2BuiltinAffect::DragonSoulQualified));
}

bool UMT2DragonSoulComponent::HasUsableStone(int32 Set) const
{
	for (int32 Type = 0; Type < SlotsPerSet; ++Type)
	{
		if (GetRemainingSeconds(GetSetSlot(Set, Type)) > 0.0) { return true; }
	}
	return false;
}

int32 UMT2DragonSoulComponent::FindFreeSlot(int32 Vnum) const
{
	const FMT2DragonSoulKey Key = FMT2DragonSoulKey::FromVnum(Vnum);
	if (!Key.IsValid()) { return INDEX_NONE; }
	const int32 First = GetPageSlot(Key.Type, Key.Grade);
	for (int32 Slot = First; Slot < First + CellsPerPage; ++Slot)
	{
		if (!FindStone(Slot)) { return Slot; }
	}
	return INDEX_NONE;
}

bool UMT2DragonSoulComponent::HasSpaceForStone(int32 Vnum) const
{
	return IsQualified() && FindFreeSlot(Vnum) != INDEX_NONE;
}

TArray<FMT2ItemBonus> UMT2DragonSoulComponent::GetActiveBonuses() const
{
	TArray<FMT2ItemBonus> Result;
	for (int32 Type = 0; ActiveSet != INDEX_NONE && Type < SlotsPerSet; ++Type)
	{
		const int32 Slot = GetSetSlot(ActiveSet, Type);
		if (GetRemainingSeconds(Slot) > 0.0) { Result.Append(FindStone(Slot)->GetBonuses()); }
	}
	return Result;
}

bool UMT2DragonSoulComponent::Notify(const FString& Message) const
{
	const AMT2PlayerCharacter* Player = GetPlayer();
	if (auto* Controller = Player ? Cast<AMT2PlayerController>(Player->GetController()) : nullptr)
	{
		Controller->SendSystemChatMessage(Message);
	}
	return false;
}

bool UMT2DragonSoulComponent::CanAct() const
{
	const AMT2PlayerCharacter* Player = GetPlayer();
	if (!Player || !Player->HasAuthority() || (Player->GetHealthComponent() && Player->GetHealthComponent()->IsDead())) { return false; }
	const auto* State = Player->GetPlayerState<AMT2PlayerState>();
	return !State || !State->GetTradeComponent() || !State->GetTradeComponent()->IsTrading() ||
		Notify(TEXT("You cannot change your Dragon Stones while trading."));
}

bool UMT2DragonSoulComponent::GiveQualification()
{
	if (!GetOwner()->HasAuthority() || !GetEffects() || IsQualified()) { return false; }
	FMT2StatusEffect Effect;
	Effect.Type = FMT2AffectIdentifier::FromBuiltin(EMT2BuiltinAffect::DragonSoulQualified);
	Effect.RemainingSeconds = -1;
	return GetEffects()->AddEffect(Effect);
}

int32 UMT2DragonSoulComponent::PlaceStone(const FMT2ItemSlot& Stone)
{
	const UMT2ItemDragonSoulTemplate* Template = ResolveStone(Stone.Vnum);
	const FMT2DragonSoulKey Key = FMT2DragonSoulKey::FromVnum(Stone.Vnum);
	const int32 Slot = FindFreeSlot(Stone.Vnum);
	if (!Template || Slot == INDEX_NONE || UMT2DragonSoulSettings::Get().GetPowerPercent(Key) <= 0.0f) { return INDEX_NONE; }
	FMT2DragonSoulStone& Added = Bag.AddDefaulted_GetRef();
	Added.Cell = Slot - BagSlotBase;
	Added.Item = Stone;
	Added.Item.Count = 1;
	Added.Item.Template = Template->GetClass();
	// Every finished stone has attributes, so one without them has just been created.
	if (Stone.GetBonuses().IsEmpty())
	{
		Added.Item.EditBonuses() = UMT2DragonSoulSettings::Get().RollBonuses(Key);
		Added.Item.RemainingWearSeconds = Template->GetDuration();
	}
	return Slot;
}

int32 UMT2DragonSoulComponent::AddStone(const FMT2ItemSlot& Stone)
{
	if (!GetOwner()->HasAuthority() || !IsQualified()) { return INDEX_NONE; }
	const int32 Slot = PlaceStone(Stone);
	if (Slot != INDEX_NONE) { StonesChanged(); }
	return Slot;
}

FMT2ItemSlot UMT2DragonSoulComponent::TakeStone(int32 BagSlot)
{
	const FMT2ItemSlot* Stone = IsBagSlot(BagSlot) && GetOwner()->HasAuthority() ? FindStone(BagSlot) : nullptr;
	if (!Stone) { return FMT2ItemSlot(); }
	const FMT2ItemSlot Taken = *Stone;
	Bag.RemoveAll([Cell = BagSlot - BagSlotBase](const FMT2DragonSoulStone& Entry) { return Entry.Cell == Cell; });
	StonesChanged();
	return Taken;
}

void UMT2DragonSoulComponent::RestoreBag(const TArray<FMT2DragonSoulStone>& InBag)
{
	if (!GetOwner()->HasAuthority()) { return; }
	Bag = InBag;
	StonesChanged();
}

void UMT2DragonSoulComponent::RestoreStones(const TArray<FMT2DragonSoulStone>& InBag, const TArray<FMT2ItemSlot>& InSets)
{
	if (!GetOwner()->HasAuthority()) { return; }
	Bag.Reset();
	TArray<FMT2ItemSlot> Unplaced;
	for (const FMT2DragonSoulStone& Stone : InBag)
	{
		const FMT2DragonSoulKey Key = FMT2DragonSoulKey::FromVnum(Stone.Item.Vnum);
		const int32 Slot = Stone.Cell + BagSlotBase;
		const int32 PageOffset = Slot - GetPageSlot(Key.Type, Key.Grade);
		if (Key.IsValid() && IsBagSlot(Slot) && PageOffset >= 0 && PageOffset < CellsPerPage && !FindStone(Slot)) { Bag.Add(Stone); }
		else { Unplaced.Add(Stone.Item); }
	}
	Sets.Reset();
	Sets.SetNum(SetCount * SlotsPerSet);
	for (int32 Index = 0; Index < InSets.Num(); ++Index)
	{
		if (InSets[Index].IsEmpty()) { continue; }
		if (Sets.IsValidIndex(Index) && FMT2DragonSoulKey::FromVnum(InSets[Index].Vnum).Type == Index % SlotsPerSet) { Sets[Index] = InSets[Index]; }
		else { Unplaced.Add(InSets[Index]); }
	}
	// Stones saved before they had a bag of their own.
	for (const FMT2ItemSlot& Stone : Unplaced) { PlaceStone(Stone); }
	WearUpdatedAt = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	StonesChanged();
	ProcessWear();
}

bool UMT2DragonSoulComponent::MoveStone(int32 FromBagSlot, int32 ToBagSlot)
{
	if (!CanAct() || !IsBagSlot(FromBagSlot) || !IsBagSlot(ToBagSlot) || FromBagSlot == ToBagSlot) { return false; }
	FMT2DragonSoulStone* From = Bag.FindByPredicate(
		[Cell = FromBagSlot - BagSlotBase](const FMT2DragonSoulStone& Entry) { return Entry.Cell == Cell; });
	if (!From || (FromBagSlot - BagSlotBase) / CellsPerPage != (ToBagSlot - BagSlotBase) / CellsPerPage || FindStone(ToBagSlot)) { return false; }
	From->Cell = ToBagSlot - BagSlotBase;
	StonesChanged();
	return true;
}

bool UMT2DragonSoulComponent::EquipStone(int32 BagSlot, int32 SetSlot)
{
	const FMT2ItemSlot* Stone = CanAct() && IsBagSlot(BagSlot) && IsSetSlot(SetSlot) ? FindStone(BagSlot) : nullptr;
	if (!Stone) { return false; }
	if (!IsQualified()) { return Notify(TEXT("You cannot use Dragon Stone Alchemy yet.")); }
	if (FMT2DragonSoulKey::FromVnum(Stone->Vnum).Type != (SetSlot - SetSlotBase) % SlotsPerSet)
	{
		return Notify(TEXT("The Dragon Stone does not fit in this slot."));
	}
	if (FindStone(SetSlot)) { return Notify(TEXT("Remove the attached Dragon Stone first.")); }
	if (Stone->RemainingWearSeconds <= 0.0) { return Notify(TEXT("This Dragon Stone has expired.")); }
	SettleWear();
	Sets[SetSlot - SetSlotBase] = *Stone;
	TakeStone(BagSlot);
	return true;
}

bool UMT2DragonSoulComponent::RemoveStone(int32 SetSlot, int32 BagSlot, int32 ExtractorSlot)
{
	if (!CanAct() || !IsSetSlot(SetSlot) || !FindStone(SetSlot)) { return false; }
	const auto* Extractor = GetInventoryTemplate<UMT2ItemExtractDragonSoulTemplate>(ExtractorSlot);
	if (ExtractorSlot != INDEX_NONE && !Extractor) { return false; }
	const FMT2DragonSoulKey Key = FMT2DragonSoulKey::FromVnum(FindStone(SetSlot)->Vnum);
	const int32 PageOffset = BagSlot - GetPageSlot(Key.Type, Key.Grade);
	const int32 TargetSlot = PageOffset >= 0 && PageOffset < CellsPerPage && !FindStone(BagSlot)
		? BagSlot : FindFreeSlot(FindStone(SetSlot)->Vnum);
	if (TargetSlot == INDEX_NONE) { return Notify(TEXT("There is not enough space in your Dragon Stone bag.")); }

	const UMT2DragonSoulSettings& Settings = UMT2DragonSoulSettings::Get();
	const float Chance = Settings.Grades.IsValidIndex(Key.Grade) ? Settings.Grades[Key.Grade].RemovalChance : 0.0f;
	const int32 Bonus = Extractor ? Extractor->BonusPercent : 0;
	if (Extractor) { GetInventory()->ConsumeItemAtSlot(ExtractorSlot); }
	SettleWear();
	FMT2DragonSoulStone Removed;
	Removed.Cell = TargetSlot - BagSlotBase;
	Swap(Removed.Item, Sets[SetSlot - SetSlotBase]);
	const bool bSaved = RollPercent(Chance * (100 + Bonus) / 100.0f);
	if (bSaved) { Bag.Add(MoveTemp(Removed)); }
	ProcessWear();
	if (!bSaved) { GiveItem(Settings.BrokenStoneItem.LoadSynchronous()); }
	Notify(bSaved ? TEXT("The Dragon Stone was removed.") : TEXT("The Dragon Stone was destroyed while it was being removed."));
	return bSaved;
}

bool UMT2DragonSoulComponent::ExtractHeart(int32 BagSlot, int32 ExtractorSlot)
{
	const auto* Extractor = GetInventoryTemplate<UMT2ItemExtractDragonHeartTemplate>(ExtractorSlot);
	if (!CanAct() || !Extractor || !IsBagSlot(BagSlot) || !FindStone(BagSlot)) { return false; }
	const UMT2DragonSoulSettings& Settings = UMT2DragonSoulSettings::Get();
	const FMT2DragonSoulKey Key = FMT2DragonSoulKey::FromVnum(FindStone(BagSlot)->Vnum);
	if (!Settings.Grades.IsValidIndex(Key.Grade)) { return false; }
	const TArray<FMT2DragonHeartOutcome>& Outcomes = Settings.Grades[Key.Grade].HeartOutcomes;
	const int32 Picked = PickWeighted(Outcomes, [](const FMT2DragonHeartOutcome& Outcome) { return Outcome.Weight; });
	if (Picked == INDEX_NONE) { return false; }
	const int32 Charge = FMath::Clamp(FMath::RoundToInt32(
		Outcomes[Picked].ChargePercent * (100 + Extractor->BonusPercent) / 100.0f), 0, 100);
	GetInventory()->ConsumeItemAtSlot(ExtractorSlot);
	TakeStone(BagSlot);
	if (Charge <= 0) { return Notify(TEXT("The extraction failed. The Dragon Stone was destroyed.")); }
	GiveItem(Settings.DragonHeartItem.LoadSynchronous(), Charge);
	Notify(TEXT("You have extracted a Dragon Heart."));
	return true;
}

bool UMT2DragonSoulComponent::ChargeStone(int32 StoneSlot, int32 ElixirSlot)
{
	if (!CanAct() || !FindStone(StoneSlot)) { return false; }
	const int32 Duration = ResolveStone(FindStone(StoneSlot)->Vnum) ? ResolveStone(FindStone(StoneSlot)->Vnum)->GetDuration() : 0;
	double Seconds = 0.0;
	if (const auto* Fixed = GetInventoryTemplate<UMT2ItemUseTimeChargeFixedTemplate>(ElixirSlot)) { Seconds = Fixed->ChargeSeconds; }
	else if (const auto* Percent = GetInventoryTemplate<UMT2ItemUseTimeChargePercentTemplate>(ElixirSlot))
	{
		Seconds = Duration * static_cast<double>(Percent->GetCharge(GetInventory()->GetSlots()[ElixirSlot])) / 100.0;
	}
	else { return false; }
	SettleWear();
	const double Added = FMath::Min(Seconds, Duration - GetRemainingSeconds(StoneSlot));
	// Shown and saved in whole seconds, so a smaller gain is none.
	if (Added < 1.0) { return Notify(TEXT("This Dragon Stone cannot be charged.")); }
	GetInventory()->ConsumeItemAtSlot(ElixirSlot);
	EditStone(StoneSlot)->RemainingWearSeconds += Added;
	StonesChanged();
	Notify(FString::Printf(TEXT("The Dragon Stone was charged with %d seconds."), FMath::RoundToInt32(Added)));
	return true;
}

bool UMT2DragonSoulComponent::ActivateSet(int32 Set)
{
	if (!CanAct() || Set < 0 || Set >= SetCount) { return false; }
	if (Set == ActiveSet) { return true; }
	if (!IsQualified()) { return Notify(TEXT("You cannot use Dragon Stone Alchemy yet.")); }
	if (!HasUsableStone(Set)) { return Notify(TEXT("There is no usable Dragon Stone in this set.")); }
	DeactivateSets();
	FMT2StatusEffect Effect;
	Effect.Kind = EMT2StatusEffectKind::DragonSoulSet;
	Effect.Type = FMT2AffectIdentifier::FromBuiltin(GetSetAffect(Set));
	Effect.RemainingSeconds = -1;
	GetEffects()->AddEffect(Effect);
	HandleStatusEffectsChanged();
	return ActiveSet == Set;
}

void UMT2DragonSoulComponent::DeactivateSets()
{
	if (!GetOwner()->HasAuthority() || !GetEffects()) { return; }
	for (int32 Set = 0; Set < SetCount; ++Set)
	{
		GetEffects()->RemoveEffectsByType(FMT2AffectIdentifier::FromBuiltin(GetSetAffect(Set)));
	}
	HandleStatusEffectsChanged();
}

void UMT2DragonSoulComponent::HandleStatusEffectsChanged()
{
	int32 NewSet = INDEX_NONE;
	for (int32 Set = 0; Set < SetCount && GetEffects(); ++Set)
	{
		if (GetEffects()->HasEffectType(FMT2AffectIdentifier::FromBuiltin(GetSetAffect(Set)))) { NewSet = Set; }
	}
	if (NewSet == ActiveSet) { return; }
	SettleWear();
	ActiveSet = NewSet;
	StonesChanged();
}

void UMT2DragonSoulComponent::SettleWear()
{
	for (int32 Type = 0; ActiveSet != INDEX_NONE && Type < SlotsPerSet; ++Type)
	{
		const int32 Slot = GetSetSlot(ActiveSet, Type);
		if (FMT2ItemSlot* Stone = EditStone(Slot)) { Stone->RemainingWearSeconds = GetRemainingSeconds(Slot); }
	}
	WearUpdatedAt = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
}

void UMT2DragonSoulComponent::ScheduleWear()
{
	if (!GetWorld()) { return; }
	GetWorld()->GetTimerManager().ClearTimer(WearTimer);
	double Delay = MaximumSettleInterval;
	for (int32 Type = 0; ActiveSet != INDEX_NONE && Type < SlotsPerSet; ++Type)
	{
		if (const double Remaining = GetRemainingSeconds(GetSetSlot(ActiveSet, Type)); Remaining > 0.0) { Delay = FMath::Min(Delay, Remaining); }
	}
	if (ActiveSet != INDEX_NONE)
	{
		GetWorld()->GetTimerManager().SetTimer(WearTimer, this, &UMT2DragonSoulComponent::ProcessWear, FMath::Max(Delay, UsedUpSeconds), false);
	}
}

void UMT2DragonSoulComponent::ProcessWear()
{
	SettleWear();
	if (ActiveSet != INDEX_NONE && !HasUsableStone(ActiveSet))
	{
		DeactivateSets();
		Notify(TEXT("Your Dragon Stones are no longer active."));
	}
	StonesChanged();
}

void UMT2DragonSoulComponent::StonesChanged()
{
	ScheduleWear();
	OnDragonSoulsChanged.Broadcast();
}

void UMT2DragonSoulComponent::OnRep_Stones()
{
	WearUpdatedAt = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	OnDragonSoulsChanged.Broadcast();
}

bool UMT2DragonSoulComponent::CanPay(int32 Fee) const
{
	const auto* State = GetPlayer()->GetPlayerState<AMT2PlayerState>();
	return (State && State->GetYang() >= Fee) || Notify(TEXT("You do not have enough Yang."));
}

void UMT2DragonSoulComponent::GiveItem(const FMT2ItemSlot& Item)
{
	if (Item.IsEmpty() || GetInventory()->AddItemSlotPartial(Item) > 0) { return; }
	const auto* State = GetPlayer()->GetPlayerState<AMT2PlayerState>();
	AMT2WorldItem::SpawnWorldItemInstance(GetWorld(), GetPlayer()->GetActorLocation(), Item, GetPlayer(),
		AMT2WorldItem::ResolvePlayerIdentity(State), State ? State->GetCharacterName() : FString(),
		UMT2GameplaySettings::Get().LootCrateOverflowOwnershipSeconds);
}

void UMT2DragonSoulComponent::GiveItem(TSubclassOf<UMT2ItemTemplate> ItemClass, int32 ChargePercent)
{
	const UMT2ItemTemplate* Template = ItemClass.GetDefaultObject();
	if (!Template) { return; }
	FMT2ItemSlot Item(Template->Vnum, Template->MakeInstanceData(1));
	if (ChargePercent > 0) { MT2ItemUtils::SetNumericSocket(Item, 0, ChargePercent); }
	GiveItem(Item);
}

void UMT2DragonSoulComponent::OpenRefinement(AActor* Npc)
{
	if (!GetOwner()->HasAuthority() || !IsQualified()) { return; }
	RefineNpc = Npc;
	bRefinementOpen = Npc != nullptr;
	if (bRefinementOpen) { ClientOpenRefinement(Npc); }
}

bool UMT2DragonSoulComponent::CanRefine() const
{
	return bRefinementOpen && RefineNpc.IsValid() && FVector::DistSquared(
		RefineNpc->GetActorLocation(), GetOwner()->GetActorLocation()) <= FMath::Square(UMT2DragonSoulSettings::Get().RefineDistance);
}

bool UMT2DragonSoulComponent::Refine(EMT2DragonSoulRefineKind Kind, const TArray<int32>& BagSlots, int32 BeanSlot)
{
	if (!CanAct() || !CanRefine()) { return false; }
	const TSet<int32> Unique(BagSlots);
	if (BagSlots.IsEmpty() || BagSlots.Num() > RefineSlotCount || Unique.Num() != BagSlots.Num()) { return false; }
	for (const int32 Slot : BagSlots)
	{
		if (!IsBagSlot(Slot) || !FindStone(Slot)) { return false; }
	}
	if (Kind != EMT2DragonSoulRefineKind::Strength) { return Combine(Kind, BagSlots); }
	return BagSlots.Num() == 1 && Strengthen(BagSlots[0], BeanSlot);
}

bool UMT2DragonSoulComponent::Combine(EMT2DragonSoulRefineKind Kind, const TArray<int32>& BagSlots)
{
	const UMT2DragonSoulSettings& Settings = UMT2DragonSoulSettings::Get();
	const bool bGrade = Kind == EMT2DragonSoulRefineKind::Grade;
	const FMT2DragonSoulKey Key = FMT2DragonSoulKey::FromVnum(FindStone(BagSlots[0])->Vnum);
	const FMT2DragonSoulCombineRules* Rules =
		bGrade ? (Settings.Grades.IsValidIndex(Key.Grade) ? &Settings.Grades[Key.Grade].Combine : nullptr)
		: (Settings.StepCombine.IsValidIndex(Key.Step) ? &Settings.StepCombine[Key.Step] : nullptr);
	if (!Rules || Rules->RequiredStones <= 0) { return Notify(TEXT("This Dragon Stone cannot be refined.")); }
	for (const int32 Slot : BagSlots)
	{
		const FMT2DragonSoulKey Other = FMT2DragonSoulKey::FromVnum(FindStone(Slot)->Vnum);
		if (Other.Type != Key.Type || Other.Grade != Key.Grade || (!bGrade && Other.Step != Key.Step))
		{
			return Notify(TEXT("That is not the right Dragon Stone."));
		}
	}
	if (BagSlots.Num() != Rules->RequiredStones) { return Notify(TEXT("You do not have enough material to refine.")); }
	if (!CanPay(Rules->Fee)) { return false; }
	const int32 Result = PickWeighted(Rules->ResultWeights, [](float Weight) { return Weight; });
	FMT2DragonSoulKey ResultKey = Key;
	(bGrade ? ResultKey.Grade : ResultKey.Step) = Result;
	if (bGrade) { ResultKey.Step = 0; }
	ResultKey.Strength = 0;
	const UMT2ItemDragonSoulTemplate* Template = ResolveStone(ResultKey.ToVnum());
	if (!Template || Settings.GetPowerPercent(ResultKey) <= 0.0f) { return Notify(TEXT("This Dragon Stone cannot be refined.")); }

	GetPlayer()->GetPlayerState<AMT2PlayerState>()->AddYang(-static_cast<int64>(Rules->Fee));
	for (const int32 Slot : BagSlots) { TakeStone(Slot); }
	DeliverRefined(FMT2ItemSlot(ResultKey.ToVnum(), Template->MakeInstanceData(1)));
	const bool bImproved = Result > (bGrade ? Key.Grade : Key.Step);
	Notify(bImproved ? TEXT("The Dragon Stone was refined.") : TEXT("The refinement failed."));
	return bImproved;
}

bool UMT2DragonSoulComponent::Strengthen(int32 BagSlot, int32 BeanSlot)
{
	const UMT2DragonSoulSettings& Settings = UMT2DragonSoulSettings::Get();
	const FMT2DragonSoulStrengthRules* Rules =
		GetInventoryTemplate<UMT2ItemMaterialDragonSoulRefineNormalTemplate>(BeanSlot) ? &Settings.NormalBean
		: GetInventoryTemplate<UMT2ItemMaterialDragonSoulRefineBlessedTemplate>(BeanSlot) ? &Settings.BlessedBean
		: GetInventoryTemplate<UMT2ItemMaterialDragonSoulRefineHolyTemplate>(BeanSlot) ? &Settings.HolyBean : nullptr;
	if (!Rules) { return Notify(TEXT("You do not have enough material to refine.")); }
	FMT2DragonSoulKey Key = FMT2DragonSoulKey::FromVnum(FindStone(BagSlot)->Vnum);
	const int32 Strength = Key.Strength;
	++Key.Strength;
	if (Settings.GetPowerPercent(Key) <= 0.0f || !Rules->ChanceByStrength.IsValidIndex(Strength))
	{
		return Notify(TEXT("This Dragon Stone has already reached the highest level."));
	}
	if (!CanPay(Rules->Fee)) { return false; }

	const bool bImproved = RollPercent(Rules->ChanceByStrength[Strength]);
	Key.Strength = bImproved ? Strength + 1 : Strength - 1;
	GetPlayer()->GetPlayerState<AMT2PlayerState>()->AddYang(-static_cast<int64>(Rules->Fee));
	GetInventory()->ConsumeItemAtSlot(BeanSlot);
	FMT2ItemSlot Stone = TakeStone(BagSlot);
	if (Key.IsValid())
	{
		Stone.Vnum = Key.ToVnum();
		Stone.EditBonuses() = Settings.RescaleBonuses(Stone.GetBonuses(), Key);
		// The original replaces the stone with a new one, which starts with its full time.
		if (const auto* Template = ResolveStone(Stone.Vnum)) { Stone.RemainingWearSeconds = Template->GetDuration(); }
		DeliverRefined(Stone);
	}
	else { ClientRefinementFinished(INDEX_NONE); }
	Notify(bImproved ? TEXT("The Dragon Stone was strengthened.")
		: Key.IsValid() ? TEXT("The attempt failed. The Dragon Stone lost one level.")
		: TEXT("The attempt failed. The Dragon Stone was destroyed."));
	return bImproved;
}

void UMT2DragonSoulComponent::DeliverRefined(const FMT2ItemSlot& Stone)
{
	const int32 Slot = AddStone(Stone);
	if (Slot == INDEX_NONE) { GiveItem(Stone); }
	ClientRefinementFinished(Slot);
}

void UMT2DragonSoulComponent::ServerMoveStone_Implementation(int32 FromBagSlot, int32 ToBagSlot) { MoveStone(FromBagSlot, ToBagSlot); }
void UMT2DragonSoulComponent::ServerEquipStone_Implementation(int32 BagSlot, int32 SetSlot) { EquipStone(BagSlot, SetSlot); }
void UMT2DragonSoulComponent::ServerRemoveStone_Implementation(int32 SetSlot, int32 BagSlot, int32 ExtractorSlot) { RemoveStone(SetSlot, BagSlot, ExtractorSlot); }
void UMT2DragonSoulComponent::ServerActivateSet_Implementation(int32 Set) { ActivateSet(Set); }
void UMT2DragonSoulComponent::ServerDeactivateSets_Implementation() { DeactivateSets(); }
void UMT2DragonSoulComponent::ServerCloseRefinement_Implementation() { bRefinementOpen = false; }

void UMT2DragonSoulComponent::ServerUseItemOnStone_Implementation(int32 StoneSlot, int32 InventorySlot)
{
	if (GetInventoryTemplate<UMT2ItemExtractDragonHeartTemplate>(InventorySlot)) { ExtractHeart(StoneSlot, InventorySlot); }
	else { ChargeStone(StoneSlot, InventorySlot); }
}

void UMT2DragonSoulComponent::ServerRefine_Implementation(EMT2DragonSoulRefineKind Kind, const TArray<int32>& BagSlots, int32 BeanSlot)
{
	Refine(Kind, BagSlots, BeanSlot);
}

void UMT2DragonSoulComponent::ClientOpenRefinement_Implementation(AActor* Npc)
{
	if (GetPlayer()) { GetPlayer()->OpenDragonSoulRefinement(Npc); }
}

void UMT2DragonSoulComponent::ClientRefinementFinished_Implementation(int32 ResultSlot)
{
	OnRefinementFinished.Broadcast(ResultSlot);
}
