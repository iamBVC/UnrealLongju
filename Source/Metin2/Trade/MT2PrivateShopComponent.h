/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "Trade/MT2PrivateShopTypes.h"
#include "MT2PrivateShopComponent.generated.h"

class AMT2PlayerCharacter;
class UMT2PrivateShopSignComponent;
class UMT2PrivateShopWidget;
class UStaticMeshComponent;

// A player's own shop (legacy "MyShop") and their visits to other players' shops. The articles stay in
// the shopkeeper's inventory until they are bought. Everybody sees the sign; only visitors get the stock.
UCLASS(ClassGroup = "MT2", meta = (BlueprintSpawnableComponent))
class METIN2_API UMT2PrivateShopComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	static constexpr int32 Columns = 5;
	static constexpr int32 Rows = 8;
	static constexpr int32 MaxSignLength = 32;
	static constexpr int32 MaxRememberedPrices = 40;
	// Legacy GOLD_MAX. Yang itself has no such limit in this project.
	static constexpr int64 MaxPrice = 2000000000;
	static constexpr float BuyDistance = 2000.0f;
	// Along each axis; the window closes when the visitor walks further away.
	static constexpr float ViewDistance = 1000.0f;

	UMT2PrivateShopComponent();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION(BlueprintPure, Category = "Private Shop")
	bool IsOpen() const { return !Sign.IsEmpty(); }
	UFUNCTION(BlueprintPure, Category = "Private Shop")
	const FString& GetSign() const { return Sign; }
	bool IsVisiting() const;
	const FMT2PrivateShopView& GetView() const { return View; }
	const TArray<FMT2PrivateShopEntry>& GetStock() const { return Stock; }
	// Server-only knowledge.
	bool IsOnSale(int32 InventorySlot) const;
	// Tells the owner why an item cannot be handled now. True while their shop is open.
	bool RefuseWhileOpen(const TCHAR* Message) const;

	// Rules shared by the window and the server.
	bool CanOffer(int32 InventorySlot) const;
	bool FitsAt(const TArray<FMT2PrivateShopEntry>& Entries, int32 Cell, int32 Vnum) const;
	// Also finds articles by their lower cells.
	const FMT2PrivateShopEntry* FindEntryAt(const TArray<FMT2PrivateShopEntry>& Entries, int32 Cell) const;

	// Server-only. Sends the owner to the window where the shop is put together.
	bool OpenBuilder(bool bRememberPrices);
	// Server-only. Uses up a Bundle unless the player owns a Silk Bundle.
	bool OpenShop(const FString& RequestedSign, const TArray<FMT2PrivateShopEntry>& Entries);
	void CloseShop();
	bool Visit(AMT2PlayerCharacter* Keeper);
	void Leave();
	bool Buy(int32 Cell);
	// Server-only. Takes articles off the shelf that the owner no longer has.
	void RefreshStock();

	UFUNCTION(Server, Reliable) void ServerOpenShop(const FString& RequestedSign, const TArray<FMT2PrivateShopEntry>& Entries);
	UFUNCTION(Server, Reliable) void ServerCloseShop();
	UFUNCTION(Server, Reliable) void ServerVisit(AMT2PlayerCharacter* Keeper);
	UFUNCTION(Server, Reliable) void ServerLeave();
	UFUNCTION(Server, Reliable) void ServerBuy(int32 Cell);

	bool Notify(const FString& Message) const;

private:
	UFUNCTION(Client, Reliable) void ClientOpenBuilder(const TArray<FMT2PrivateShopPrice>& Prices);
	UFUNCTION() void OnRep_Sign();
	UFUNCTION() void OnRep_View();

	AMT2PlayerCharacter* GetPlayer() const;
	bool CanTradeNow() const;
	bool CanOpenShop() const;
	int32 FindBundle(bool bSilk) const;
	void SetView(AMT2PlayerCharacter* Keeper, const TArray<FMT2PrivateShopEntry>& Entries);
	void SendStock();
	void RememberPrices() const;
	void RefreshStall();
	UMT2PrivateShopWidget* GetOrCreateWidget();

	UPROPERTY(ReplicatedUsing = OnRep_Sign)
	FString Sign;
	UPROPERTY(ReplicatedUsing = OnRep_View)
	FMT2PrivateShopView View;

	UPROPERTY(Transient)
	TArray<FMT2PrivateShopEntry> Stock;
	TArray<TWeakObjectPtr<UMT2PrivateShopComponent>> Guests;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> StallMesh;
	UPROPERTY(Transient)
	TObjectPtr<UMT2PrivateShopSignComponent> SignPlate;
	UPROPERTY(Transient)
	TObjectPtr<UMT2PrivateShopWidget> Widget;
};
