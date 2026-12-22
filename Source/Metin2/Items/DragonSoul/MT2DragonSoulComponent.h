/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "Items/DragonSoul/MT2DragonSoulTypes.h"
#include "MT2DragonSoulComponent.generated.h"

class AMT2PlayerCharacter;
class UMT2InventoryComponent;
class UMT2ItemDragonSoulTemplate;
class UMT2StatusEffectComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FMT2DragonSoulsChangedSignature);

// Bag, sets and refinement of a player's Dragon Souls. Every stone has one slot number: bag slots start
// at BagSlotBase and set slots at SetSlotBase, so neither can be mistaken for an inventory slot.
// Stones wear out only while their set is active and stay where they are when no time is left.
UCLASS(BlueprintType, ClassGroup = "MT2", meta = (BlueprintSpawnableComponent))
class METIN2_API UMT2DragonSoulComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	static constexpr int32 SetCount = 2;
	static constexpr int32 SlotsPerSet = FMT2DragonSoulKey::TypeCount;
	static constexpr int32 CellsPerPage = 32;
	static constexpr int32 BagSize = FMT2DragonSoulKey::TypeCount * FMT2DragonSoulKey::GradeCount * CellsPerPage;
	static constexpr int32 BagSlotBase = 1000;
	static constexpr int32 SetSlotBase = 2000;
	static constexpr int32 RefineSlotCount = 15;

	static bool IsBagSlot(int32 Slot) { return Slot >= BagSlotBase && Slot < BagSlotBase + BagSize; }
	static bool IsSetSlot(int32 Slot) { return Slot >= SetSlotBase && Slot < SetSlotBase + SetCount * SlotsPerSet; }
	static int32 GetPageSlot(int32 Type, int32 Grade) { return BagSlotBase + (Type * FMT2DragonSoulKey::GradeCount + Grade) * CellsPerPage; }
	static int32 GetSetSlot(int32 Set, int32 Type) { return SetSlotBase + Set * SlotsPerSet + Type; }

	UMT2DragonSoulComponent();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// Null when the slot is empty. The stone's remaining time is the last settled one.
	const FMT2ItemSlot* FindStone(int32 Slot) const;
	// The stone with its remaining time as of now; empty when the slot is.
	FMT2ItemSlot GetStone(int32 Slot) const;
	double GetRemainingSeconds(int32 Slot) const;
	const TArray<FMT2DragonSoulStone>& GetBag() const { return Bag; }
	const TArray<FMT2ItemSlot>& GetSets() const { return Sets; }

	UFUNCTION(BlueprintPure, Category = "Dragon Soul")
	bool IsQualified() const;
	// INDEX_NONE while no set is active.
	UFUNCTION(BlueprintPure, Category = "Dragon Soul")
	int32 GetActiveSet() const { return ActiveSet; }
	bool HasUsableStone(int32 Set) const;
	bool HasSpaceForStone(int32 Vnum) const;
	// Bonuses of the active set's stones that still have time.
	TArray<FMT2ItemBonus> GetActiveBonuses() const;

	// Everything below is server-only.
	bool GiveQualification();
	// Puts one stone in the bag; a stone without attributes is new and gets them now. Returns its slot,
	// or INDEX_NONE when the character is not qualified or the page is full.
	int32 AddStone(const FMT2ItemSlot& Stone);
	// Removes and returns a stone from the bag, for drops and trades.
	FMT2ItemSlot TakeStone(int32 BagSlot);
	void RestoreStones(const TArray<FMT2DragonSoulStone>& InBag, const TArray<FMT2ItemSlot>& InSets);
	void RestoreBag(const TArray<FMT2DragonSoulStone>& InBag);

	bool MoveStone(int32 FromBagSlot, int32 ToBagSlot);
	bool EquipStone(int32 BagSlot, int32 SetSlot);
	// The stone can break. ExtractorSlot is an optional inventory slot with an item that improves the chance.
	bool RemoveStone(int32 SetSlot, int32 BagSlot, int32 ExtractorSlot);
	bool ExtractHeart(int32 BagSlot, int32 ExtractorSlot);
	bool ChargeStone(int32 StoneSlot, int32 ElixirSlot);
	bool ActivateSet(int32 Set);
	void DeactivateSets();

	void OpenRefinement(AActor* Npc);
	bool CanRefine() const;
	// BeanSlot is an inventory slot, only used to change the strength.
	bool Refine(EMT2DragonSoulRefineKind Kind, const TArray<int32>& BagSlots, int32 BeanSlot);

	UFUNCTION(Server, Reliable)
	void ServerMoveStone(int32 FromBagSlot, int32 ToBagSlot);
	UFUNCTION(Server, Reliable)
	void ServerEquipStone(int32 BagSlot, int32 SetSlot);
	UFUNCTION(Server, Reliable)
	void ServerRemoveStone(int32 SetSlot, int32 BagSlot, int32 ExtractorSlot);
	// Extracts a heart or charges the stone, depending on the inventory item.
	UFUNCTION(Server, Reliable)
	void ServerUseItemOnStone(int32 StoneSlot, int32 InventorySlot);
	UFUNCTION(Server, Reliable)
	void ServerActivateSet(int32 Set);
	UFUNCTION(Server, Reliable)
	void ServerDeactivateSets();
	UFUNCTION(Server, Reliable)
	void ServerRefine(EMT2DragonSoulRefineKind Kind, const TArray<int32>& BagSlots, int32 BeanSlot);
	UFUNCTION(Server, Reliable)
	void ServerCloseRefinement();

	UFUNCTION(Client, Reliable)
	void ClientOpenRefinement(AActor* Npc);
	// ResultSlot is INDEX_NONE when nothing was produced or it did not fit in the bag.
	UFUNCTION(Client, Reliable)
	void ClientRefinementFinished(int32 ResultSlot);

	// Stones, sets or the active set changed. Fires on the server and on the owning client.
	UPROPERTY(BlueprintAssignable, Category = "Dragon Soul")
	FMT2DragonSoulsChangedSignature OnDragonSoulsChanged;

	DECLARE_MULTICAST_DELEGATE_OneParam(FMT2DragonSoulSlotSignature, int32);
	FMT2DragonSoulSlotSignature OnRefinementFinished;

private:
	UFUNCTION()
	void HandleStatusEffectsChanged();
	UFUNCTION()
	void OnRep_Stones();

	AMT2PlayerCharacter* GetPlayer() const;
	UMT2InventoryComponent* GetInventory() const;
	UMT2StatusEffectComponent* GetEffects() const;
	const UMT2ItemDragonSoulTemplate* ResolveStone(int32 Vnum) const;
	FMT2ItemSlot* EditStone(int32 Slot);
	int32 FindFreeSlot(int32 Vnum) const;
	int32 PlaceStone(const FMT2ItemSlot& Stone);
	template <typename T>
	const T* GetInventoryTemplate(int32 InventorySlot) const;
	// Alive, not trading and on the server; tells the player why not.
	bool CanAct() const;
	bool Notify(const FString& Message) const;
	bool CanPay(int32 Fee) const;
	void GiveItem(const FMT2ItemSlot& Item);
	void GiveItem(TSubclassOf<UMT2ItemTemplate> ItemClass, int32 ChargePercent = 0);
	bool Combine(EMT2DragonSoulRefineKind Kind, const TArray<int32>& BagSlots);
	bool Strengthen(int32 BagSlot, int32 BeanSlot);
	void DeliverRefined(const FMT2ItemSlot& Stone);

	// Writes the elapsed time into the active stones. A set without usable stones is switched off.
	void SettleWear();
	void ScheduleWear();
	void ProcessWear();
	void StonesChanged();

	UPROPERTY(ReplicatedUsing = OnRep_Stones)
	TArray<FMT2DragonSoulStone> Bag;

	// SetCount * SlotsPerSet entries; the position inside a set is the stone's type.
	UPROPERTY(ReplicatedUsing = OnRep_Stones)
	TArray<FMT2ItemSlot> Sets;

	// Mirrors the active-set status effect, which is what gets saved.
	UPROPERTY(ReplicatedUsing = OnRep_Stones)
	int32 ActiveSet = INDEX_NONE;

	TWeakObjectPtr<AActor> RefineNpc;
	bool bRefinementOpen = false;
	// World time of the values in Sets: last settled on the server, last received on the client.
	double WearUpdatedAt = 0.0;
	FTimerHandle WearTimer;
};
