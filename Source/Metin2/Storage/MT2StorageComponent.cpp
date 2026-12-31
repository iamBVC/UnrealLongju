/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "Storage/MT2StorageComponent.h"

#include "Async/Async.h"
#include "Authentication/MT2AuthenticationUtils.h"
#include "Blueprint/UserWidget.h"
#include "Characters/MT2PlayerCharacter.h"
#include "Components/MT2HealthComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/World.h"
#include "Items/DragonSoul/MT2DragonSoulComponent.h"
#include "Items/MT2InventoryComponent.h"
#include "Items/MT2ItemPersistence.h"
#include "Items/MT2ItemUtils.h"
#include "Items/Templates/MT2ItemDragonSoulTemplate.h"
#include "Items/Templates/MT2ItemUniqueTemplate.h"
#include "Net/UnrealNetwork.h"
#include "Persistence/MT2PersistenceComponent.h"
#include "Persistence/MT2PersistenceManager.h"
#include "Player/MT2PlayerController.h"
#include "Player/MT2PlayerState.h"
#include "Quests/MT2QuestManagerComponent.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "TimerManager.h"
#include "Trade/MT2PrivateShopComponent.h"
#include "UI/MT2GameHUDWidget.h"
#include "UI/MT2HUD.h"
#include "UI/MT2InventoryWidget.h"
#include "UI/MT2StorageWidget.h"
#include "UI/MT2WidgetUtils.h"

const TCHAR* const UMT2StorageComponent::DefaultPassword = TEXT("000000");

namespace
{
	bool IsValidStoragePassword(const FString& Password)
	{
		return !Password.IsEmpty() && Password.Len() <= UMT2StorageComponent::MaxPasswordLength;
	}

	UMT2PersistenceComponent* GetPersistence(const AMT2PlayerCharacter* Player)
	{
		const AMT2PlayerState* State = Player ? Player->GetPlayerState<AMT2PlayerState>() : nullptr;
		return State ? State->GetPersistenceComponent() : nullptr;
	}
}

UMT2StorageComponent::UMT2StorageComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UMT2StorageComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(UMT2StorageComponent, View, COND_OwnerOnly);
}

void UMT2StorageComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (GetWorld()) { GetWorld()->GetTimerManager().ClearTimer(CheckTimer); }
	if (Window) { Window->RemoveFromParent(); }
	if (PasswordWindow) { PasswordWindow->RemoveFromParent(); }
	if (ChangePasswordWindow) { ChangePasswordWindow->RemoveFromParent(); }
	Super::EndPlay(EndPlayReason);
}

AMT2PlayerCharacter* UMT2StorageComponent::GetPlayer() const
{
	return Cast<AMT2PlayerCharacter>(GetOwner());
}

bool UMT2StorageComponent::Notify(const FString& Message) const
{
	const AMT2PlayerCharacter* Player = GetPlayer();
	if (auto* Controller = Player ? Cast<AMT2PlayerController>(Player->GetController()) : nullptr)
	{
		Controller->SendSystemChatMessage(Message);
	}
	return false;
}

const FMT2StoredItem* UMT2StorageComponent::FindItemAt(const UObject* Context, const TArray<FMT2StoredItem>& Items, int32 Cell)
{
	return Items.FindByPredicate([Context, Cell](const FMT2StoredItem& Entry)
	{
		const int32 Below = Cell - Entry.Cell;
		return Below >= 0 && Below % Columns == 0 && Below / Columns < MT2ItemUtils::GetInventorySize(Context, Entry.Item.Vnum);
	});
}

bool UMT2StorageComponent::FitsAt(int32 Cell, int32 Vnum, int32 IgnoredCell) const
{
	const int32 Size = MT2ItemUtils::GetInventorySize(this, Vnum);
	if (Cell < 0 || Cell >= View.Pages * CellsPerPage || Cell % CellsPerPage / Columns + Size > Rows) { return false; }
	for (int32 Row = 0; Row < Size; ++Row)
	{
		const FMT2StoredItem* Other = FindItemAt(this, Items, Cell + Row * Columns);
		if (Other && Other->Cell != IgnoredCell) { return false; }
	}
	return true;
}

int32 UMT2StorageComponent::CountPages() const
{
	const UMT2InventoryComponent* Inventory = GetPlayer() ? GetPlayer()->GetInventoryComponent() : nullptr;
	return Inventory && Inventory->GetWornUniqueItems().ContainsByPredicate(
		[](const UMT2ItemUniqueTemplate* Item) { return Item && Item->bEnlargesStorage; }) ? MaxPages : 1;
}

void UMT2StorageComponent::AskPassword()
{
	if (!GetOwner()->HasAuthority()) { return; }
	OpenPosition = GetOwner()->GetActorLocation();
	ClientAskPassword();
}

bool UMT2StorageComponent::IsNearOpenPosition() const
{
	if (!OpenPosition) { return false; }
	const FVector Away = GetOwner()->GetActorLocation() - *OpenPosition;
	return FMath::Max(FMath::Abs(Away.X), FMath::Abs(Away.Y)) <= MaxDistance;
}

bool UMT2StorageComponent::CanOpenNow() const
{
	const AMT2PlayerCharacter* Player = GetPlayer();
	if (Player->GetHealthComponent()->IsDead()) { return false; }
	if (!IsNearOpenPosition()) { return Notify(TEXT("[Storeroom] You are too far away from the storeroom to open it.")); }
	return (!Player->IsTradingOrSelling() && !Player->GetPrivateShop()->IsVisiting()) ||
		Notify(TEXT("You cannot open a storeroom while another window is open."));
}

void UMT2StorageComponent::Open(const FString& Password)
{
	if (!GetPlayer() || !GetOwner()->HasAuthority() || bBusy) { return; }
	if (!IsValidStoragePassword(Password)) { Notify(TEXT("[Storeroom] You have entered the wrong password.")); return; }
	if (IsOpen()) { Notify(TEXT("[Storeroom] The storeroom is already open.")); return; }
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now < NextOpenTime) { Notify(TEXT("[Storeroom] You have to wait 10 seconds before you can open the storeroom again.")); return; }
	if (!CanOpenNow()) { return; }
	NextOpenTime = Now + WaitSeconds;
	LastOpenTime = Now;
	bBusy = true;
	Load([this, Password](bool bSucceeded)
	{
		if (!bSucceeded)
		{
			bBusy = false;
			Notify(TEXT("[Storeroom] The storeroom is not available right now."));
			return;
		}
		CheckPassword(Password, [this](bool bCorrect)
		{
			bBusy = false;
			if (!bCorrect) { ClientWrongPassword(); }
			// The player may have died, left or started a trade in the meantime.
			else if (CanOpenNow()) { FinishOpen(); }
		});
	});
}

void UMT2StorageComponent::Load(TFunction<void(bool)> Completion)
{
	if (bLoaded) { Completion(true); return; }
	UMT2PersistenceManager* Manager = UMT2PersistenceManager::Get(this);
	const UMT2PersistenceComponent* Persistence = GetPersistence(GetPlayer());
	if (!Manager || !Manager->IsPersistenceEnabled() || !Persistence || Persistence->GetOwnerId().IsEmpty())
	{
		// Nothing is saved at all: the storeroom lasts as long as the character.
		bLoaded = true;
		Completion(true);
		return;
	}
	Manager->LoadRecord(TEXT("storage"), Persistence->GetOwnerId(),
		[WeakThis = TWeakObjectPtr<UMT2StorageComponent>(this), Completion = MoveTemp(Completion)](FMT2PersistenceLoadResult&& Result)
	{
		UMT2StorageComponent* This = WeakThis.Get();
		if (!This) { return; }
		if (Result.bSucceeded) { This->LoadFromJson(Result.Record.PayloadJson); }
		Completion(This->bLoaded);
	});
}

void UMT2StorageComponent::LoadFromJson(const FString& Json)
{
	TSharedPtr<FJsonObject> Root;
	if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Root) || !Root) { return; }
	Root->TryGetStringField(TEXT("password_salt"), PasswordSalt);
	Root->TryGetStringField(TEXT("password_hash"), PasswordHash);
	Items.Reset();
	const TArray<TSharedPtr<FJsonValue>>* Saved = nullptr;
	if (Root->TryGetArrayField(TEXT("items"), Saved))
	{
		for (const TSharedPtr<FJsonValue>& Value : *Saved)
		{
			const TSharedPtr<FJsonObject>* Item = nullptr;
			if (!Value || !Value->TryGetObject(Item)) { continue; }
			FMT2StoredItem Entry;
			(*Item)->TryGetNumberField(TEXT("slot"), Entry.Cell);
			Entry.Item = MT2ItemPersistence::FromJson(this, **Item);
			if (!Entry.Item.IsEmpty()) { Items.Add(MoveTemp(Entry)); }
		}
	}
	bLoaded = true;
}

TSharedPtr<FJsonObject> UMT2StorageComponent::SaveToJson() const
{
	if (!bLoaded) { return nullptr; }
	TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
	Root->SetStringField(TEXT("password_salt"), PasswordSalt);
	Root->SetStringField(TEXT("password_hash"), PasswordHash);
	TArray<TSharedPtr<FJsonValue>> Saved;
	for (const FMT2StoredItem& Entry : Items)
	{
		Saved.Add(MakeShared<FJsonValueObject>(MT2ItemPersistence::ToJson(this, Entry.Item, 0, Entry.Cell)));
	}
	Root->SetArrayField(TEXT("items"), Saved);
	return Root;
}

void UMT2StorageComponent::CheckPassword(const FString& Password, TFunction<void(bool)> Completion) const
{
	if (PasswordHash.IsEmpty()) { Completion(Password == DefaultPassword); return; }
	Async(EAsyncExecution::ThreadPool, [WeakThis = TWeakObjectPtr<const UMT2StorageComponent>(this), Password,
		Salt = PasswordSalt, Hash = PasswordHash, Completion = MoveTemp(Completion)]() mutable
	{
		const bool bCorrect = MT2Authentication::VerifyPassword(Password, Salt, Hash);
		AsyncTask(ENamedThreads::GameThread, [WeakThis, bCorrect, Completion = MoveTemp(Completion)]
		{
			if (WeakThis.IsValid()) { Completion(bCorrect); }
		});
	});
}

void UMT2StorageComponent::FinishOpen()
{
	RemoveExpiredItems();
	SendView(CountPages());
	GetWorld()->GetTimerManager().SetTimer(CheckTimer, this, &UMT2StorageComponent::CheckOpen, 1.0f, true);
}

void UMT2StorageComponent::Close()
{
	if (!IsOpen() || !GetOwner()->HasAuthority()) { return; }
	NextOpenTime = GetWorld()->GetTimeSeconds() + WaitSeconds;
	GetWorld()->GetTimerManager().ClearTimer(CheckTimer);
	SendView(0);
	if (UMT2PersistenceComponent* Persistence = GetPersistence(GetPlayer())) { Persistence->RequestSave(true); }
}

void UMT2StorageComponent::CheckOpen()
{
	if (!IsNearOpenPosition()) { Close(); return; }
	const int32 Before = Items.Num();
	RemoveExpiredItems();
	if (Items.Num() != Before) { SendView(View.Pages); }
}

void UMT2StorageComponent::RemoveExpiredItems()
{
	const int64 Now = FDateTime::UtcNow().ToUnixTimestamp();
	const int32 Removed = Items.RemoveAll([Now](const FMT2StoredItem& Entry) { return Entry.Item.RealtimeExpiresAt > 0 && Entry.Item.RealtimeExpiresAt <= Now; });
	UMT2PersistenceComponent* Persistence = Removed > 0 ? GetPersistence(GetPlayer()) : nullptr;
	if (Persistence) { Persistence->MarkDirty(); }
}

void UMT2StorageComponent::Changed()
{
	SendView(View.Pages);
	if (UMT2PersistenceComponent* Persistence = GetPersistence(GetPlayer())) { Persistence->MarkDirty(); }
}

void UMT2StorageComponent::SendView(int32 Pages)
{
	View.Pages = Pages;
	View.Items = Items.FilterByPredicate([Pages](const FMT2StoredItem& Entry) { return Entry.Cell < Pages * CellsPerPage; });
	OnRep_View();
	GetOwner()->ForceNetUpdate();
}

void UMT2StorageComponent::ChangePassword(const FString& OldPassword, const FString& NewPassword)
{
	if (!IsOpen() || bBusy || !GetOwner()->HasAuthority()) { return; }
	if (!IsValidStoragePassword(OldPassword) || !IsValidStoragePassword(NewPassword))
	{
		Notify(TEXT("[Storeroom] You have entered the wrong password."));
		return;
	}
	bBusy = true;
	CheckPassword(OldPassword, [this, NewPassword](bool bCorrect)
	{
		if (!bCorrect)
		{
			bBusy = false;
			Notify(TEXT("[Storeroom] The old password is wrong."));
			return;
		}
		Async(EAsyncExecution::ThreadPool, [WeakThis = TWeakObjectPtr<UMT2StorageComponent>(this), NewPassword]
		{
			FString Salt, Hash;
			const bool bHashed = MT2Authentication::HashPassword(NewPassword, Salt, Hash);
			AsyncTask(ENamedThreads::GameThread, [WeakThis, bHashed, Salt, Hash]
			{
				UMT2StorageComponent* This = WeakThis.Get();
				if (!This) { return; }
				This->bBusy = false;
				if (!bHashed) { return; }
				This->PasswordSalt = Salt;
				This->PasswordHash = Hash;
				This->Notify(TEXT("[Storeroom] The storeroom password has been changed."));
				if (UMT2PersistenceComponent* Persistence = GetPersistence(This->GetPlayer())) { Persistence->RequestSave(true); }
			});
		});
	});
}

bool UMT2StorageComponent::Deposit(int32 InventorySlot, int32 Cell)
{
	AMT2PlayerCharacter* Player = GetPlayer();
	if (!IsOpen() || !GetOwner()->HasAuthority() || Player->GetHealthComponent()->IsDead()) { return false; }
	UMT2InventoryComponent* Inventory = Player->GetInventoryComponent();
	const FMT2ItemSlot* Item = Inventory->FindItem(InventorySlot);
	const UMT2ItemTemplate* Template = Item ? MT2ItemUtils::ResolveTemplate(this, Item->Vnum) : nullptr;
	if (!Template) { return false; }
	const AMT2PlayerState* State = Player->GetPlayerState<AMT2PlayerState>();
	const bool bInQuest = State && State->GetQuestManagerComponent() && State->GetQuestManagerComponent()->HasPendingConversation();
	if (bInQuest || !FitsAt(Cell, Item->Vnum)) { return Notify(TEXT("[Storeroom] You cannot move the item there.")); }
	constexpr int32 AntiStorage = 1 << 17;
	// The original refuses the Thief's Gloves by number.
	constexpr int32 ThiefsGloves = 71009;
	if ((Template->AntiFlags & AntiStorage) != 0 || Item->Vnum == ThiefsGloves || Item->GetAutoRecoveryState().bActive)
	{
		return Notify(TEXT("[Storeroom] This item cannot be stored."));
	}
	FMT2StoredItem Entry;
	Entry.Cell = Cell;
	Entry.Item = Inventory->TakeItem(InventorySlot);
	if (Entry.Item.IsEmpty()) { return false; }
	Entry.Item.bNewlyAcquired = false;
	Items.Add(MoveTemp(Entry));
	Changed();
	return true;
}

bool UMT2StorageComponent::Withdraw(int32 Cell, int32 InventorySlot)
{
	AMT2PlayerCharacter* Player = GetPlayer();
	if (!IsOpen() || !GetOwner()->HasAuthority() || Player->GetHealthComponent()->IsDead()) { return false; }
	const FMT2StoredItem* Entry = FindItemAt(this, View.Items, Cell);
	if (!Entry) { return false; }
	const bool bDragonSoul = MT2ItemUtils::ResolveTemplate<UMT2ItemDragonSoulTemplate>(this, Entry->Item.Vnum) != nullptr;
	if (bDragonSoul != UMT2DragonSoulComponent::IsBagSlot(InventorySlot) ||
		(bDragonSoul ? Player->GetDragonSoulComponent()->AddStone(Entry->Item) == INDEX_NONE
			: !Player->GetInventoryComponent()->PlaceItem(InventorySlot, Entry->Item)))
	{
		return Notify(TEXT("[Storeroom] You cannot move the item there."));
	}
	Items.RemoveAll([TopCell = Entry->Cell](const FMT2StoredItem& Stored) { return Stored.Cell == TopCell; });
	Changed();
	return true;
}

bool UMT2StorageComponent::Move(int32 FromCell, int32 ToCell)
{
	if (!IsOpen() || !GetOwner()->HasAuthority() || GetPlayer()->GetHealthComponent()->IsDead() ||
		ToCell < 0 || ToCell >= View.Pages * CellsPerPage || FromCell < 0 || FromCell >= View.Pages * CellsPerPage) { return false; }
	FMT2StoredItem* From = const_cast<FMT2StoredItem*>(FindItemAt(this, Items, FromCell));
	FMT2StoredItem* To = const_cast<FMT2StoredItem*>(FindItemAt(this, Items, ToCell));
	if (!From || From->Cell == ToCell) { return false; }
	if (To && To != From)
	{
		const UMT2ItemTemplate* Template = MT2ItemUtils::ResolveTemplate(this, From->Item.Vnum);
		const int32 Moved = Template && MT2ItemUtils::HaveSameInstanceData(From->Item, To->Item)
			? FMath::Min(From->Item.Count, Template->GetMaxStackSize() - To->Item.Count) : 0;
		if (Moved <= 0) { return false; }
		To->Item.Count += Moved;
		From->Item.Count -= Moved;
		Items.RemoveAll([](const FMT2StoredItem& Entry) { return Entry.Item.Count <= 0; });
	}
	else
	{
		if (!FitsAt(ToCell, From->Item.Vnum, From->Cell)) { return false; }
		From->Cell = ToCell;
	}
	Changed();
	return true;
}

bool UMT2StorageComponent::RefuseTravel() const
{
	if (IsOpen()) { Notify(TEXT("You cannot use this item while another window is open.")); return true; }
	if (!GetWorld() || GetWorld()->GetTimeSeconds() - LastOpenTime >= WaitSeconds) { return false; }
	Notify(TEXT("You cannot use this item within 10 seconds of opening the storeroom."));
	return true;
}

void UMT2StorageComponent::ServerAskPassword_Implementation() { if (!IsOpen() && GetPlayer() && !GetPlayer()->GetHealthComponent()->IsDead()) { AskPassword(); } }
void UMT2StorageComponent::ServerOpen_Implementation(const FString& Password) { Open(Password); }
void UMT2StorageComponent::ServerClose_Implementation() { Close(); }
void UMT2StorageComponent::ServerChangePassword_Implementation(const FString& OldPassword, const FString& NewPassword) { ChangePassword(OldPassword, NewPassword); }
void UMT2StorageComponent::ServerDeposit_Implementation(int32 InventorySlot, int32 Cell) { Deposit(InventorySlot, Cell); }
void UMT2StorageComponent::ServerWithdraw_Implementation(int32 Cell, int32 InventorySlot) { Withdraw(Cell, InventorySlot); }
void UMT2StorageComponent::ServerMove_Implementation(int32 FromCell, int32 ToCell) { Move(FromCell, ToCell); }

template <typename T>
T* UMT2StorageComponent::GetOrCreateWidget(TObjectPtr<T>& Widget, FName PathKey)
{
	const AMT2PlayerCharacter* Player = GetPlayer();
	APlayerController* Controller = Player && Player->IsLocallyControlled() ? Cast<APlayerController>(Player->GetController()) : nullptr;
	if (!Widget && Controller && Controller->IsLocalController())
	{
		Widget = MT2WidgetUtils::CreateFromBlueprint<T>(Controller, PathKey);
		if (Widget) { Widget->AddToViewport(60); }
	}
	return Widget;
}

void UMT2StorageComponent::ClientAskPassword_Implementation()
{
	if (UMT2StoragePasswordWidget* Dialog = GetOrCreateWidget(PasswordWindow, TEXT("UI_MT2StoragePassword"))) { Dialog->Open(); }
}

void UMT2StorageComponent::ClientWrongPassword_Implementation()
{
	if (UMT2StoragePasswordWidget* Dialog = GetOrCreateWidget(PasswordWindow, TEXT("UI_MT2StoragePassword"))) { Dialog->ShowWrongPassword(); }
}

void UMT2StorageComponent::ShowChangePassword()
{
	if (UMT2StorageChangePasswordWidget* Dialog = GetOrCreateWidget(ChangePasswordWindow, TEXT("UI_MT2StorageChangePassword"))) { Dialog->Open(); }
}

void UMT2StorageComponent::OnRep_View()
{
	if (!Window && !IsOpen()) { return; }
	UMT2StorageWidget* Shown = GetOrCreateWidget(Window, TEXT("UI_MT2Storage"));
	if (!Shown) { return; }
	const bool bWasOpen = Shown->IsOpen();
	Shown->ShowView();
	if (!IsOpen() && ChangePasswordWindow) { ChangePasswordWindow->Close(); }
	if (bWasOpen || !IsOpen()) { return; }
	const APlayerController* Controller = Cast<APlayerController>(GetPlayer()->GetController());
	const AMT2HUD* HUD = Controller ? Cast<AMT2HUD>(Controller->GetHUD()) : nullptr;
	const UMT2GameHUDWidget* GameHUD = HUD ? HUD->GetGameHUDWidget() : nullptr;
	if (UMT2InventoryWidget* Inventory = GameHUD ? GameHUD->GetInventoryWidget() : nullptr) { Inventory->OpenInventory(); }
}
