/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "Items/Use/MT2DetectorItemTemplate.h"
#include "Characters/MT2PlayerCharacter.h"
#include "Components/MT2HealthComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Items/MT2InventoryComponent.h"
#include "Items/MT2ItemUtils.h"
#include "Mobs/MT2Mob.h"
#include "Particles/ParticleSystem.h"
#include "Player/MT2PlayerController.h"
#include "Sound/SoundBase.h"
#include "World/MT2MapAttributes.h"

namespace
{
	void Notify(const AMT2PlayerCharacter& Character, const FText& Message)
	{
		if (AMT2PlayerController* Controller = Cast<AMT2PlayerController>(Character.GetController()))
		{
			Controller->SendSystemChatMessage(Message.ToString());
		}
	}
}

void UMT2DetectorItemTemplate::PlayUseVisual(
	AMT2PlayerCharacter& Character, int32 Variant, const FVector& Location) const
{
	const TSoftObjectPtr<UParticleSystem>* Effect = SignalEffects.Find(static_cast<EMT2DetectorSignal>(Variant));
	if (Effect)
	{
		PlayGroundVisual(Character, *Effect, SignalSound, (Location - Character.GetActorLocation()).Rotation().Yaw);
	}
}

EMT2DetectorSignal UMT2MetinDetectorItemTemplate::GetSignal(double Distance)
{
	return Distance < 10000.0 ? EMT2DetectorSignal::Medium
		: Distance < 70000.0 ? EMT2DetectorSignal::Small : EMT2DetectorSignal::Large;
}

EMT2ItemUseExecution UMT2MetinDetectorItemTemplate::ExecuteUse(
	AMT2PlayerCharacter& Character, UMT2InventoryComponent& Inventory, int32 InventorySlot) const
{
	UWorld* World = Character.GetWorld();
	if (!Character.HasAuthority() || !World || !Inventory.GetSlots().IsValidIndex(InventorySlot))
	{
		return EMT2ItemUseExecution::Rejected;
	}
	const UMT2MapAttributeSubsystem* Maps = World->GetSubsystem<UMT2MapAttributeSubsystem>();
	uint8 MapFlags = 0;
	const AMT2MapPresentationActor* CurrentMap = Maps ? Maps->FindMapAt(Character.GetActorLocation(), MapFlags) : nullptr;
	const AMT2Mob* Nearest = nullptr;
	double NearestDistance = TNumericLimits<double>::Max();
	for (TActorIterator<AMT2Mob> It(World); It; ++It)
	{
		if (!It->IsMetinStone() || It->IsActorBeingDestroyed() || It->GetHealthComponent()->IsDead() ||
			(CurrentMap && Maps->FindMapAt(It->GetActorLocation(), MapFlags) != CurrentMap))
		{
			continue;
		}
		const double Distance = FVector::Dist2D(Character.GetActorLocation(), It->GetActorLocation());
		if (Distance < NearestDistance)
		{
			NearestDistance = Distance;
			Nearest = *It;
		}
	}
	if (Nearest)
	{
		Character.ClientPlayItemVisual(GetClass(), static_cast<int32>(GetSignal(NearestDistance)), Nearest->GetActorLocation());
	}
	else
	{
		Notify(Character, NSLOCTEXT("MT2Detector", "NoStone", "The detector does not sense any Metin stone."));
	}

	const int32 Uses = MT2ItemUtils::GetNumericSocket(Inventory.GetSlots()[InventorySlot], 0) + 1;
	if (Uses < MaximumUses)
	{
		return Inventory.SetItemSocketValue(InventorySlot, 0, Uses)
			? EMT2ItemUseExecution::Accepted : EMT2ItemUseExecution::Rejected;
	}
	Character.ClientPlayItemVisual(GetClass(), static_cast<int32>(EMT2DetectorSignal::Found), Character.GetActorLocation());
	return EMT2ItemUseExecution::Consume;
}

EMT2DetectorSignal UMT2TreasureDetectorItemTemplate::GetSignal(double Distance)
{
	return Distance < 1000.0 ? EMT2DetectorSignal::Found : Distance < 20000.0 ? EMT2DetectorSignal::Small
		: Distance < 70000.0 ? EMT2DetectorSignal::Medium : EMT2DetectorSignal::Large;
}

const FMT2DetectorRewardTier* UMT2TreasureDetectorItemTemplate::FindTier(int32 Uses) const
{
	for (const FMT2DetectorRewardTier& Tier : RewardTiers)
	{
		if (Uses <= Tier.WithinUses)
		{
			return &Tier;
		}
	}
	return nullptr;
}

const FMT2DetectorReward* UMT2TreasureDetectorItemTemplate::SelectReward(const FMT2DetectorRewardTier& Tier, int32 Roll)
{
	for (const FMT2DetectorReward& Reward : Tier.Rewards)
	{
		if (Roll <= Reward.ChancePercent)
		{
			return &Reward;
		}
		Roll -= Reward.ChancePercent;
	}
	return nullptr;
}

EMT2ItemUseExecution UMT2TreasureDetectorItemTemplate::ExecuteUse(
	AMT2PlayerCharacter& Character, UMT2InventoryComponent& Inventory, int32 InventorySlot) const
{
	if (!Character.HasAuthority() || !Inventory.GetSlots().IsValidIndex(InventorySlot) || !Character.GetWorld())
	{
		return EMT2ItemUseExecution::Rejected;
	}
	const FMT2ItemSlot& Item = Inventory.GetSlots()[InventorySlot];
	const int32 Uses = MT2ItemUtils::GetNumericSocket(Item, 0) + 1;
	FVector Treasure(MT2ItemUtils::GetNumericSocket(Item, 1), MT2ItemUtils::GetNumericSocket(Item, 2),
		Character.GetActorLocation().Z);
	if (Uses == 1)
	{
		const UMT2MapAttributeSubsystem* Maps = Character.GetWorld()->GetSubsystem<UMT2MapAttributeSubsystem>();
		if (!Maps || !Maps->FindRandomWalkableLocation(Character.GetActorLocation(), Treasure))
		{
			Notify(Character, NSLOCTEXT("MT2Detector", "NoTreasure", "The detector does not seem to work in this place."));
			return EMT2ItemUseExecution::Rejected;
		}
		Treasure.X = FMath::RoundToInt(Treasure.X);
		Treasure.Y = FMath::RoundToInt(Treasure.Y);
	}

	const EMT2DetectorSignal Signal = GetSignal(FVector::Dist2D(Character.GetActorLocation(), Treasure));
	if (Signal == EMT2DetectorSignal::Found || Uses >= MaximumUses)
	{
		TSubclassOf<UMT2ItemTemplate> RewardClass = ConsolationItem;
		int32 RewardCount = 1;
		if (Signal == EMT2DetectorSignal::Found)
		{
			const FMT2DetectorRewardTier* Tier = FindTier(Uses);
			const FMT2DetectorReward* Reward = Tier ? SelectReward(*Tier, FMath::RandRange(1, 100)) : nullptr;
			RewardClass = Reward ? Reward->ItemTemplate : nullptr;
			RewardCount = Reward ? Reward->Count : 0;
		}
		const UMT2ItemTemplate* RewardItem = RewardClass.GetDefaultObject();
		// Atomic: with a full bag the detector stays and nothing is lost.
		if (!Inventory.ExchangeItemAtSlot(InventorySlot, 1, RewardItem ? RewardItem->Vnum : 0, RewardItem ? RewardCount : 0))
		{
			Notify(Character, NSLOCTEXT("MT2Detector", "NoSpace", "There is not enough space in your inventory."));
			return EMT2ItemUseExecution::Rejected;
		}
		if (Signal == EMT2DetectorSignal::Found)
		{
			Notify(Character, NSLOCTEXT("MT2Detector", "Found", "The detector vanishes in a mysterious light."));
			Character.MulticastPlayItemVisual(GetClass(), static_cast<int32>(Signal), Treasure);
		}
		else
		{
			Notify(Character, NSLOCTEXT("MT2Detector", "Exhausted", "The detector disappears without a trace."));
		}
		return EMT2ItemUseExecution::Accepted;
	}

	if (!Inventory.SetItemSocketValue(InventorySlot, 0, Uses) ||
		!Inventory.SetItemSocketValue(InventorySlot, 1, FMath::RoundToInt(Treasure.X)) ||
		!Inventory.SetItemSocketValue(InventorySlot, 2, FMath::RoundToInt(Treasure.Y)))
	{
		return EMT2ItemUseExecution::Rejected;
	}
	Character.MulticastPlayItemVisual(GetClass(), static_cast<int32>(Signal), Treasure);
	return EMT2ItemUseExecution::Accepted;
}
