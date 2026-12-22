/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "Items/Use/MT2FireworkItemTemplate.h"
#include "Characters/MT2PlayerCharacter.h"
#include "Effects/MT2FireworkActor.h"

EMT2ItemUseExecution UMT2FireworkItemTemplate::ExecuteUse(
	AMT2PlayerCharacter& Character, UMT2InventoryComponent& Inventory, int32 InventorySlot) const
{
	if (!Character.HasAuthority() || Bursts.IsEmpty())
	{
		return EMT2ItemUseExecution::Rejected;
	}
	const float Yaw = Character.GetActorRotation().Yaw + FMath::FRandRange(-SpreadDegrees, SpreadDegrees);
	const FVector Destination = Character.GetActorLocation() +
		FRotator(0.0f, Yaw, 0.0f).Vector() * FMath::FRandRange(FlightDistance.X, FlightDistance.Y) +
		FVector(0.0, 0.0, FMath::FRandRange(BurstHeight.X, BurstHeight.Y));
	Character.MulticastPlayItemVisual(GetClass(), FMath::RandHelper(Bursts.Num()), Destination);
	return EMT2ItemUseExecution::Consume;
}

void UMT2FireworkItemTemplate::PlayUseVisual(
	AMT2PlayerCharacter& Character, int32 Variant, const FVector& Location) const
{
	if (Bursts.IsValidIndex(Variant))
	{
		AMT2FireworkActor::Launch(Character, *this, Bursts[Variant], Location);
	}
}
