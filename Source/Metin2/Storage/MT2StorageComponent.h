/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "Items/MT2ItemTypes.h"
#include "MT2StorageComponent.generated.h"

class AMT2PlayerCharacter;
class FJsonObject;
class UMT2StorageChangePasswordWidget;
class UMT2StoragePasswordWidget;
class UMT2StorageWidget;

USTRUCT()
struct METIN2_API FMT2StoredItem
{
	GENERATED_BODY()

	// The uppermost cell of the item, counted through all pages.
	UPROPERTY()
	int32 Cell = INDEX_NONE;
	UPROPERTY()
	FMT2ItemSlot Item;
};

// What the owner sees. No pages: the storeroom is closed.
USTRUCT()
struct METIN2_API FMT2StorageView
{
	GENERATED_BODY()

	UPROPERTY()
	int32 Pages = 0;
	UPROPERTY()
	TArray<FMT2StoredItem> Items;
};

// The storeroom (legacy "safebox"). It belongs to the account and is read the first time a character opens
// it; from then on it is saved together with that character. Items beyond the visible pages are only hidden.
UCLASS(ClassGroup = "MT2", meta = (BlueprintSpawnableComponent))
class METIN2_API UMT2StorageComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	static constexpr int32 Columns = 5;
	static constexpr int32 Rows = 9;
	static constexpr int32 CellsPerPage = Columns * Rows;
	static constexpr int32 MaxPages = 3;
	static constexpr int32 MaxPasswordLength = 6;
	static const TCHAR* const DefaultPassword;
	static constexpr double WaitSeconds = 10.0;
	// Along each axis; the storeroom closes when its owner walks further away.
	static constexpr float MaxDistance = 1000.0f;

	UMT2StorageComponent();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	bool IsOpen() const { return View.Pages > 0; }
	const FMT2StorageView& GetView() const { return View; }
	// Also finds items by their lower cells.
	static const FMT2StoredItem* FindItemAt(const UObject* Context, const TArray<FMT2StoredItem>& Items, int32 Cell);

	// Everything below is server-only.
	// Three pages while a Storage Chest is worn.
	int32 CountPages() const;
	// The storeroom can only be opened where the password was asked for.
	void AskPassword();
	void Open(const FString& Password);
	void Close();
	void ChangePassword(const FString& OldPassword, const FString& NewPassword);
	// InventorySlot can also be a Dragon Soul bag slot.
	bool Deposit(int32 InventorySlot, int32 Cell);
	bool Withdraw(int32 Cell, int32 InventorySlot);
	bool Move(int32 FromCell, int32 ToCell);
	// True, with a message, while the storeroom is open and shortly after it was opened.
	bool RefuseTravel() const;

	// Null until the storeroom was read.
	TSharedPtr<FJsonObject> SaveToJson() const;
	void LoadFromJson(const FString& Json);

	// The storeroom button of the inventory asks for the password anywhere.
	UFUNCTION(Server, Reliable) void ServerAskPassword();
	UFUNCTION(Server, Reliable) void ServerOpen(const FString& Password);
	UFUNCTION(Server, Reliable) void ServerClose();
	UFUNCTION(Server, Reliable) void ServerChangePassword(const FString& OldPassword, const FString& NewPassword);
	UFUNCTION(Server, Reliable) void ServerDeposit(int32 InventorySlot, int32 Cell);
	UFUNCTION(Server, Reliable) void ServerWithdraw(int32 Cell, int32 InventorySlot);
	UFUNCTION(Server, Reliable) void ServerMove(int32 FromCell, int32 ToCell);

	// Local player.
	void ShowChangePassword();

private:
	UFUNCTION(Client, Reliable) void ClientAskPassword();
	UFUNCTION(Client, Reliable) void ClientWrongPassword();
	UFUNCTION() void OnRep_View();

	AMT2PlayerCharacter* GetPlayer() const;
	bool Notify(const FString& Message) const;
	bool CanOpenNow() const;
	bool IsNearOpenPosition() const;
	void Load(TFunction<void(bool)> Completion);
	// Slow on purpose, so it runs on another thread. The answer comes back on the game thread.
	void CheckPassword(const FString& Password, TFunction<void(bool)> Completion) const;
	void FinishOpen();
	bool FitsAt(int32 Cell, int32 Vnum, int32 IgnoredCell = INDEX_NONE) const;
	void RemoveExpiredItems();
	void CheckOpen();
	void Changed();
	void SendView(int32 Pages);
	template <typename T>
	T* GetOrCreateWidget(TObjectPtr<T>& Widget, FName PathKey);

	UPROPERTY(ReplicatedUsing = OnRep_View)
	FMT2StorageView View;

	UPROPERTY(Transient)
	TArray<FMT2StoredItem> Items;
	// Empty while the password was never changed.
	FString PasswordSalt;
	FString PasswordHash;
	bool bLoaded = false;
	// A request is waiting for the database or for a password check.
	bool bBusy = false;
	TOptional<FVector> OpenPosition;
	double NextOpenTime = 0.0;
	double LastOpenTime = -WaitSeconds;
	FTimerHandle CheckTimer;

	UPROPERTY(Transient)
	TObjectPtr<UMT2StorageWidget> Window;
	UPROPERTY(Transient)
	TObjectPtr<UMT2StoragePasswordWidget> PasswordWindow;
	UPROPERTY(Transient)
	TObjectPtr<UMT2StorageChangePasswordWidget> ChangePasswordWindow;
};
