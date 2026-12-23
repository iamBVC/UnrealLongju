/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/


#pragma once

#include "CoreMinimal.h"
#include "Marriage/MT2MarriageTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MT2MarriageSubsystem.generated.h"

class AMT2PlayerCharacter;
class AMT2PlayerState;
class FJsonObject;
class FMT2PersistenceBackend;
class UMT2ItemUniqueTemplate;
class UMT2ServerRuntimeSubsystem;

// Marriages and wedding parties.
//
// One process decides: the coordinator, or this process when there is none (offline play and PIE).
// Map servers keep a copy of what concerns their players, send requests and receive the results, so
// a couple can be on different servers. In a single process the same requests are handled directly.
UCLASS()
class METIN2_API UMT2MarriageSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UMT2MarriageSubsystem* Get(const UObject* WorldContext);
	// Persistent character id; the character name in sessions without one (PIE).
	static FString GetCharacterId(const AMT2PlayerState* State);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	const FMT2Marriage* FindMarriage(const FString& CharacterId);
	bool IsMarried(const AMT2PlayerState* State);
	bool IsEngaged(const AMT2PlayerState* State);
	// The spouse's player when it is on this server.
	AMT2PlayerState* FindSpouse(const AMT2PlayerState* State);

	bool Engage(AMT2PlayerState* First, AMT2PlayerState* Second);
	void Marry(const AMT2PlayerState* State);
	void Divorce(const AMT2PlayerState* State);

	// Bonus of a couple jewel worn by the player or by the spouse on the same server; 0 without one.
	int32 GetBonus(const AMT2PlayerCharacter* Player, EMT2MarriageBonus Bonus);
	void AddLovePointsForExperience(const AMT2PlayerState* State, int64 Experience);
	// The Wedding Ring: takes the player to the spouse, on any map of the same channel.
	bool TeleportToSpouse(AMT2PlayerCharacter& Player);

	// ---- wedding party ----
	const TArray<FMT2Wedding>& GetWeddings() const { return Weddings; }
	bool IsAtOwnWedding(const AMT2PlayerState* State);
	void JoinWedding(const AMT2PlayerState* State, const FString& CoupleId);
	void EndWedding(const AMT2PlayerState* State);
	void SetWeddingMusic(const AMT2PlayerState* State, bool bEnabled);
	void SetWeddingNight(const AMT2PlayerState* State, bool bEnabled);
	bool IsWeddingMusicPlaying(const AMT2PlayerState* State) const;

	// Ends the parties whose time is over. Runs every few seconds.
	void UpdateWeddings(int64 Now);
	// Sends pending love points and refreshes what this server's players see.
	void RefreshPlayers();

	// ---- messages, called by the server runtime ----
	void HandleRequest(const FString& Type, const TSharedRef<FJsonObject>& Message);
	void HandlePush(const FString& Type, const TSharedRef<FJsonObject>& Message);
	void HandleCharacterPresence(const FString& CharacterId, bool bOnline);
	TSharedRef<FJsonObject> MakeWeddingList() const;

private:
	struct FParty
	{
		bool bMusic = false;
		bool bNight = false;
	};

	UMT2ServerRuntimeSubsystem* GetRuntime() const;
	FMT2PersistenceBackend* GetStore() const;
	// False on map servers and on clients.
	bool IsDecidingProcess() const;
	void Submit(const TSharedRef<FJsonObject>& Message);
	bool Push(const FString& CharacterId, const TSharedRef<FJsonObject>& Message);
	void PushState(const FString& CharacterId);
	void PushWeddings();
	void SetWeddings(TArray<FMT2Wedding> NewWeddings);
	bool IsOnline(const FString& CharacterId) const;

	void AddMarriage(const FMT2Marriage& Marriage);
	void RemoveMarriage(const FMT2Marriage& Marriage);
	void Save(const FMT2Marriage& Marriage);
	void CloseWedding(int32 Index);

	AMT2PlayerState* FindPlayer(const FString& CharacterId) const;
	FMT2Wedding* FindWedding(const FString& CoupleId);
	const FMT2Wedding* FindAttendedWedding(const FString& CharacterId) const;
	bool IsOnWeddingMap(const AMT2PlayerState* State) const;
	void EnterWedding(AMT2PlayerState* State);
	void BeginLeaving(const FMT2Wedding& Wedding);
	void SendGuestsHome();
	void SendHome(AMT2PlayerState& State, const FMT2WeddingGuest* Guest);
	bool TravelToSpouse(AMT2PlayerCharacter& Player, int32 MapIndex, const FVector2D& GlobalPosition);
	void Tick();

	TMap<FString, TSharedPtr<FMT2Marriage>> Marriages;
	// Characters already looked up in the database.
	TSet<FString> LoadedCharacters;
	TSet<FString> OnlineElsewhere;
	TArray<FMT2Wedding> Weddings;
	TMap<FString, FParty> Parties;
	TMap<FString, FMT2WeddingGuest> LeavingGuests;
	TMap<FString, int64> PendingLovePoints;
	bool bWeddingsKnown = false;
	mutable bool bUnfinishedRemoved = false;
	FTimerHandle TickTimer;
	FTimerHandle LeaveTimer;
};
