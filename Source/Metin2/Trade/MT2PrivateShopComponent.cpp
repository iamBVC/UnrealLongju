/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "Trade/MT2PrivateShopComponent.h"

#include "Blueprint/UserWidget.h"
#include "Characters/MT2PlayerCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Components/MT2HealthComponent.h"
#include "Components/MT2StatusEffectComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Config/MT2GameplaySettings.h"
#include "Config/MT2PathSettings.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Items/DragonSoul/MT2DragonSoulComponent.h"
#include "Items/MT2InventoryComponent.h"
#include "Items/MT2ItemUtils.h"
#include "Items/Use/MT2PrivateShopItemTemplate.h"
#include "Mounts/MT2MountComponent.h"
#include "Net/UnrealNetwork.h"
#include "Player/MT2PlayerController.h"
#include "Player/MT2PlayerState.h"
#include "Quests/MT2QuestManagerComponent.h"
#include "Storage/MT2StorageComponent.h"
#include "Trade/MT2TradeComponent.h"
#include "UI/MT2GameHUDWidget.h"
#include "UI/MT2HUD.h"
#include "UI/MT2InventoryWidget.h"
#include "UI/MT2PrivateShopSignComponent.h"
#include "UI/MT2PrivateShopWidget.h"
#include "UI/MT2WidgetUtils.h"

UMT2PrivateShopComponent::UMT2PrivateShopComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UMT2PrivateShopComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UMT2PrivateShopComponent, Sign);
	DOREPLIFETIME_CONDITION(UMT2PrivateShopComponent, View, COND_OwnerOnly);
}

void UMT2PrivateShopComponent::BeginPlay()
{
	Super::BeginPlay();
	if (IsOpen()) { OnRep_Sign(); } // The sign may have replicated before BeginPlay.
}

void UMT2PrivateShopComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		CloseShop();
		Leave();
	}
	if (Widget) { Widget->RemoveFromParent(); }
	Super::EndPlay(EndPlayReason);
}

AMT2PlayerCharacter* UMT2PrivateShopComponent::GetPlayer() const
{
	return Cast<AMT2PlayerCharacter>(GetOwner());
}

bool UMT2PrivateShopComponent::IsVisiting() const
{
	return View.Keeper && View.Keeper != GetPlayer();
}

bool UMT2PrivateShopComponent::Notify(const FString& Message) const
{
	const AMT2PlayerCharacter* Player = GetPlayer();
	if (auto* Controller = Player ? Cast<AMT2PlayerController>(Player->GetController()) : nullptr)
	{
		Controller->SendSystemChatMessage(Message);
	}
	return false;
}

bool UMT2PrivateShopComponent::RefuseWhileOpen(const TCHAR* Message) const
{
	if (!IsOpen()) { return false; }
	Notify(Message);
	return true;
}

bool UMT2PrivateShopComponent::IsOnSale(int32 InventorySlot) const
{
	return Stock.ContainsByPredicate([InventorySlot](const FMT2PrivateShopEntry& Entry) { return Entry.InventorySlot == InventorySlot; });
}

bool UMT2PrivateShopComponent::CanOffer(int32 InventorySlot) const
{
	const UMT2InventoryComponent* Inventory = GetPlayer() ? GetPlayer()->GetInventoryComponent() : nullptr;
	const FMT2ItemSlot* Item = Inventory ? Inventory->FindItem(InventorySlot) : nullptr;
	const UMT2ItemTemplate* Template = Item ? MT2ItemUtils::ResolveTemplate(this, Item->Vnum) : nullptr;
	constexpr int32 AntiPrivateShop = 1 << 16;
	return Template && (Template->AntiFlags & AntiPrivateShop) == 0 && Inventory->CanTradeItemAtSlot(InventorySlot);
}

const FMT2PrivateShopEntry* UMT2PrivateShopComponent::FindEntryAt(const TArray<FMT2PrivateShopEntry>& Entries, int32 Cell) const
{
	return Entries.FindByPredicate([this, Cell](const FMT2PrivateShopEntry& Entry)
	{
		const int32 Below = Cell - Entry.Cell;
		return Below >= 0 && Below % Columns == 0 && Below / Columns < MT2ItemUtils::GetInventorySize(this, Entry.Item.Vnum);
	});
}

bool UMT2PrivateShopComponent::FitsAt(const TArray<FMT2PrivateShopEntry>& Entries, int32 Cell, int32 Vnum) const
{
	const int32 Size = MT2ItemUtils::GetInventorySize(this, Vnum);
	if (Cell < 0 || Cell / Columns + Size > Rows) { return false; }
	for (int32 Row = 0; Row < Size; ++Row)
	{
		if (FindEntryAt(Entries, Cell + Row * Columns)) { return false; }
	}
	return true;
}

bool UMT2PrivateShopComponent::CanTradeNow() const
{
	const AMT2PlayerCharacter* Player = GetPlayer();
	return Player && Player->HasAuthority() && !Player->GetHealthComponent()->IsDead() &&
		!Player->IsTradingOrSelling() && !Player->GetStorageComponent()->IsOpen();
}

bool UMT2PrivateShopComponent::CanOpenShop() const
{
	const AMT2PlayerCharacter* Player = GetPlayer();
	const AMT2PlayerState* State = Player ? Player->GetPlayerState<AMT2PlayerState>() : nullptr;
	if (!State || Player->IsStunned()) { return false; }
	const UMT2QuestManagerComponent* Quests = State->GetQuestManagerComponent();
	if (!CanTradeNow() || (Quests && Quests->HasPendingConversation()))
	{
		return Notify(TEXT("You cannot open a private shop while another window is open."));
	}
	// Legacy looks at the visible body, which an armour or a costume changes.
	constexpr EMT2ItemWearFlag BodyPositions[] = {EMT2ItemWearFlag::Body, EMT2ItemWearFlag::CostumeBody};
	const TArray<FMT2ItemSlot>& Worn = Player->GetInventoryComponent()->GetEquipment();
	for (const EMT2ItemWearFlag Body : BodyPositions)
	{
		const int32 Position = static_cast<int32>(Body);
		if (Worn.IsValidIndex(Position) && !Worn[Position].IsEmpty())
		{
			return Notify(TEXT("You have to take off your armour to open a private shop."));
		}
	}
	return true;
}

int32 UMT2PrivateShopComponent::FindBundle(bool bSilk) const
{
	const UMT2InventoryComponent* Inventory = GetPlayer()->GetInventoryComponent();
	for (int32 Slot = 0; Slot < Inventory->GetSlots().Num(); ++Slot)
	{
		const auto* Bundle = Cast<UMT2PrivateShopItemTemplate>(Inventory->GetTemplateAtSlot(Slot));
		if (Bundle && Bundle->bRemembersPrices == bSilk && !IsOnSale(Slot)) { return Slot; }
	}
	return INDEX_NONE;
}

bool UMT2PrivateShopComponent::OpenBuilder(bool bRememberPrices)
{
	if (!CanOpenShop()) { return false; }
	ClientOpenBuilder(bRememberPrices ? GetPlayer()->GetPlayerState<AMT2PlayerState>()->GetPrivateShopPrices()
		: TArray<FMT2PrivateShopPrice>());
	return true;
}

bool UMT2PrivateShopComponent::OpenShop(const FString& RequestedSign, const TArray<FMT2PrivateShopEntry>& Entries)
{
	FString NewSign;
	for (const TCHAR Letter : RequestedSign) { NewSign.AppendChar(FChar::IsControl(Letter) ? TEXT(' ') : Letter); }
	NewSign = NewSign.TrimStartAndEnd().Left(MaxSignLength).TrimEnd();
	if (NewSign.IsEmpty() || Entries.IsEmpty() || Entries.Num() > Columns * Rows || !CanOpenShop()) { return false; }

	AMT2PlayerCharacter* Player = GetPlayer();
	UMT2InventoryComponent* Inventory = Player->GetInventoryComponent();
	TArray<FMT2PrivateShopEntry> NewStock;
	for (const FMT2PrivateShopEntry& Entry : Entries)
	{
		const FMT2ItemSlot* Item = Inventory->FindItem(Entry.InventorySlot);
		if (!Item || Entry.Price <= 0 || Entry.Price > MaxPrice || Item->Count != Entry.Item.Count ||
			!MT2ItemUtils::HaveSameInstanceData(*Item, Entry.Item) || !CanOffer(Entry.InventorySlot) ||
			!FitsAt(NewStock, Entry.Cell, Item->Vnum) ||
			NewStock.ContainsByPredicate([&Entry](const FMT2PrivateShopEntry& Other) { return Other.InventorySlot == Entry.InventorySlot; }))
		{
			return Notify(TEXT("You cannot sell this item in a private shop."));
		}
		FMT2PrivateShopEntry& Added = NewStock.Add_GetRef(Entry);
		Added.Item = *Item;
	}
	// A bundle that is itself on sale cannot pay for the shop.
	Stock = NewStock;
	const bool bSilk = FindBundle(true) != INDEX_NONE;
	if (!bSilk && FindBundle(false) == INDEX_NONE)
	{
		Stock.Reset();
		return false;
	}
	if (!Player->GetMountComponent()->Dismount())
	{
		Stock.Reset();
		return false;
	}

	Leave();
	if (bSilk) { RememberPrices(); }
	else { Inventory->ConsumeItemAtSlot(FindBundle(false)); }
	Player->GetStatusEffectComponent()->RemoveEffectsByType(FMT2AffectIdentifier::FromBuiltin(EMT2BuiltinAffect::Polymorph));
	Sign = NewSign;
	OnRep_Sign();
	SendStock();
	return true;
}

void UMT2PrivateShopComponent::RememberPrices() const
{
	TArray<FMT2PrivateShopPrice> Prices;
	for (const FMT2PrivateShopEntry& Entry : Stock)
	{
		FMT2PrivateShopPrice& Price = Prices.AddDefaulted_GetRef();
		Price.Vnum = Entry.Item.Vnum;
		Price.Price = Entry.Price / FMath::Max(Entry.Item.Count, 1);
	}
	GetPlayer()->GetPlayerState<AMT2PlayerState>()->RememberPrivateShopPrices(Prices);
}

void UMT2PrivateShopComponent::CloseShop()
{
	if (!IsOpen() || !GetOwner()->HasAuthority()) { return; }
	Sign.Reset();
	Stock.Reset();
	const TArray<TWeakObjectPtr<UMT2PrivateShopComponent>> LeavingGuests = MoveTemp(Guests);
	Guests.Reset();
	for (const TWeakObjectPtr<UMT2PrivateShopComponent>& Guest : LeavingGuests)
	{
		if (Guest.IsValid()) { Guest->SetView(nullptr, {}); }
	}
	SetView(nullptr, {});
	OnRep_Sign();
}

bool UMT2PrivateShopComponent::Visit(AMT2PlayerCharacter* Keeper)
{
	UMT2PrivateShopComponent* Shop = Keeper && Keeper != GetOwner() ? Keeper->GetPrivateShop() : nullptr;
	if (!Shop || !Shop->IsOpen() || !GetPlayer() || GetPlayer()->GetHealthComponent()->IsDead()) { return false; }
	if (!CanTradeNow()) { return Notify(TEXT("You cannot visit a private shop while another window is open.")); }
	if (FVector::Dist2D(Keeper->GetActorLocation(), GetOwner()->GetActorLocation()) > BuyDistance) { return false; }
	Leave();
	Shop->Guests.Add(this);
	Shop->SendStock();
	return true;
}

void UMT2PrivateShopComponent::Leave()
{
	if (!IsVisiting() || !GetOwner()->HasAuthority()) { return; }
	if (UMT2PrivateShopComponent* Shop = View.Keeper->GetPrivateShop()) { Shop->Guests.Remove(this); }
	SetView(nullptr, {});
}

bool UMT2PrivateShopComponent::Buy(int32 Cell)
{
	AMT2PlayerCharacter* Player = GetPlayer();
	AMT2PlayerCharacter* Keeper = IsVisiting() ? View.Keeper.Get() : nullptr;
	UMT2PrivateShopComponent* Shop = Keeper ? Keeper->GetPrivateShop() : nullptr;
	AMT2PlayerState* BuyerState = Player ? Player->GetPlayerState<AMT2PlayerState>() : nullptr;
	AMT2PlayerState* KeeperState = Keeper ? Keeper->GetPlayerState<AMT2PlayerState>() : nullptr;
	if (!Shop || !Shop->IsOpen() || !BuyerState || !KeeperState || !CanTradeNow() ||
		FVector::Dist2D(Keeper->GetActorLocation(), Player->GetActorLocation()) > BuyDistance)
	{
		return false;
	}
	const FMT2PrivateShopEntry* Found = FindEntryAt(Shop->Stock, Cell);
	if (!Found) { return Notify(TEXT("Sold Out")); }
	// The stock changes while the item moves.
	const FMT2PrivateShopEntry Entry = *Found;
	if (BuyerState->GetYang() < Entry.Price) { return Notify(TEXT("You do not have enough Yang.")); }
	if (KeeperState->GetYang() > MAX_int64 - Entry.Price) { return false; }
	UMT2InventoryComponent* KeeperInventory = Keeper->GetInventoryComponent();
	if (!KeeperInventory->ExecuteAtomicTrade(*Player->GetInventoryComponent(), {Entry.InventorySlot}, {Entry.Item}, {}, {}))
	{
		Shop->RefreshStock();
		return Notify(Shop->IsOnSale(Entry.InventorySlot) ? TEXT("Your inventory is full.") : TEXT("Sold Out"));
	}
	BuyerState->SetYang(BuyerState->GetYang() - Entry.Price);
	const int32 TaxPercent = FMath::Clamp(UMT2GameplaySettings::Get().PrivateShopTaxPercent, 0, 100);
	KeeperState->AddYang(Entry.Price - Entry.Price * TaxPercent / 100);
	Shop->RefreshStock();
	return true;
}

void UMT2PrivateShopComponent::RefreshStock()
{
	const UMT2InventoryComponent* Inventory = GetPlayer() ? GetPlayer()->GetInventoryComponent() : nullptr;
	if (!IsOpen() || !Inventory || !GetOwner()->HasAuthority()) { return; }
	const int32 Removed = Stock.RemoveAll([Inventory](const FMT2PrivateShopEntry& Entry)
	{
		const FMT2ItemSlot* Item = Inventory->FindItem(Entry.InventorySlot);
		return !Item || Item->Count != Entry.Item.Count || !MT2ItemUtils::HaveSameInstanceData(*Item, Entry.Item);
	});
	if (Removed > 0) { SendStock(); }
}

void UMT2PrivateShopComponent::SendStock()
{
	SetView(GetPlayer(), Stock);
	TArray<FMT2PrivateShopEntry> Shown = Stock;
	for (FMT2PrivateShopEntry& Entry : Shown) { Entry.InventorySlot = INDEX_NONE; }
	for (const TWeakObjectPtr<UMT2PrivateShopComponent>& Guest : Guests)
	{
		if (Guest.IsValid()) { Guest->SetView(GetPlayer(), Shown); }
	}
}

void UMT2PrivateShopComponent::SetView(AMT2PlayerCharacter* Keeper, const TArray<FMT2PrivateShopEntry>& Entries)
{
	View.Keeper = Keeper;
	View.Entries = Entries;
	OnRep_View();
	if (GetOwner()) { GetOwner()->ForceNetUpdate(); }
}

void UMT2PrivateShopComponent::OnRep_Sign()
{
	if (AMT2PlayerCharacter* Player = GetPlayer()) { Player->HandlePrivateShopChanged(); }
	RefreshStall();
}

void UMT2PrivateShopComponent::OnRep_View()
{
	if (Widget || View.Keeper)
	{
		if (UMT2PrivateShopWidget* Window = GetOrCreateWidget()) { Window->ShowView(); }
	}
}

void UMT2PrivateShopComponent::RefreshStall()
{
	AMT2PlayerCharacter* Player = GetPlayer();
	if (!Player || !GetWorld() || GetNetMode() == NM_DedicatedServer) { return; }
	const float HalfHeight = Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	if (IsOpen() && !StallMesh)
	{
		StallMesh = NewObject<UStaticMeshComponent>(Player);
		StallMesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, UMT2PathSettings::Path(TEXT("PrivateShopMesh"))));
		StallMesh->SetupAttachment(Player->GetCapsuleComponent());
		// Static meshes are imported facing +Y, the other way round than character meshes.
		StallMesh->SetRelativeLocationAndRotation(FVector(0.0, 0.0, -HalfHeight), FRotator(0.0, -90.0, 0.0));
		// Clickable, but neither the camera nor anybody walking by bumps into it.
		StallMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		StallMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
		StallMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
		StallMesh->RegisterComponent();

		SignPlate = NewObject<UMT2PrivateShopSignComponent>(Player);
		SignPlate->SetupAttachment(Player->GetCapsuleComponent());
		// Hangs right below the name, so the two never cover each other.
		SignPlate->SetRelativeLocation(FVector(0.0, 0.0, HalfHeight + 8.0));
		SignPlate->RegisterComponent();
	}
	if (StallMesh)
	{
		StallMesh->SetVisibility(IsOpen());
		StallMesh->SetCollisionEnabled(IsOpen() ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
		SignPlate->SetSign(Sign);
		// The equipment switches single parts with their visibility, which this leaves alone.
		Player->GetMesh()->SetHiddenInGame(IsOpen(), true);
	}
}

UMT2PrivateShopWidget* UMT2PrivateShopComponent::GetOrCreateWidget()
{
	AMT2PlayerCharacter* Player = GetPlayer();
	APlayerController* Controller = Player && Player->IsLocallyControlled() ? Cast<APlayerController>(Player->GetController()) : nullptr;
	if (!Widget && Controller && Controller->IsLocalController())
	{
		Widget = MT2WidgetUtils::CreateFromBlueprint<UMT2PrivateShopWidget>(Controller, TEXT("UI_MT2PrivateShop"));
		if (Widget) { Widget->AddToViewport(60); }
	}
	return Widget;
}

void UMT2PrivateShopComponent::ClientOpenBuilder_Implementation(const TArray<FMT2PrivateShopPrice>& Prices)
{
	UMT2PrivateShopWidget* Window = GetOrCreateWidget();
	if (!Window) { return; }
	Window->OpenBuilder(Prices);
	const APlayerController* Controller = Cast<APlayerController>(GetPlayer()->GetController());
	const AMT2HUD* HUD = Controller ? Cast<AMT2HUD>(Controller->GetHUD()) : nullptr;
	const UMT2GameHUDWidget* GameHUD = HUD ? HUD->GetGameHUDWidget() : nullptr;
	if (UMT2InventoryWidget* Inventory = GameHUD ? GameHUD->GetInventoryWidget() : nullptr) { Inventory->OpenInventory(); }
}

void UMT2PrivateShopComponent::ServerOpenShop_Implementation(const FString& RequestedSign, const TArray<FMT2PrivateShopEntry>& Entries)
{
	OpenShop(RequestedSign, Entries);
}

void UMT2PrivateShopComponent::ServerCloseShop_Implementation() { CloseShop(); }
void UMT2PrivateShopComponent::ServerVisit_Implementation(AMT2PlayerCharacter* Keeper) { Visit(Keeper); }
void UMT2PrivateShopComponent::ServerLeave_Implementation() { Leave(); }
void UMT2PrivateShopComponent::ServerBuy_Implementation(int32 Cell) { Buy(Cell); }
