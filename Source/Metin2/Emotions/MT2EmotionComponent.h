/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/


#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "Emotions/MT2EmotionTypes.h"
#include "MT2EmotionComponent.generated.h"

class AMT2PlayerCharacter;
class UAnimMontage;
class UAnimSequence;

// Emotions of one player: clapping, dancing, kissing... They need an Emotion Mask, or a wedding.
//
// Emotions with a partner need the partner's consent, which lasts until one of the two leaves the
// map; married players do not need it for their spouse.
UCLASS(ClassGroup = "MT2", meta = (BlueprintSpawnableComponent))
class METIN2_API UMT2EmotionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMT2EmotionComponent();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// Local player: performs the emotion, with the selected player when it needs a partner.
	void RequestEmotion(EMT2Emotion Emotion);
	// Local player: the other player may perform emotions together with this one.
	void RequestAllow(AMT2PlayerCharacter* Other);

	// Server. The reason stays empty when there is nothing to tell the player.
	bool TryPerform(EMT2Emotion Emotion, AMT2PlayerCharacter* Partner, FText& OutReason);
	bool Allow(AMT2PlayerCharacter* Other);
	bool HasAllowed(const AMT2PlayerCharacter* Other) const;
	bool CanUseEmotions() const;

	// In the middle of a kiss: unable to do anything else.
	bool IsHeld() const { return bHeld; }

	static UAnimSequence* FindAnimation(const AMT2PlayerCharacter& Player, FName Action, int32 Variant);
	static UAnimSequence* FindEmotionAnimation(
		const FMT2EmotionDefinition& Emotion, const AMT2PlayerCharacter& Player, const AMT2PlayerCharacter* Partner, bool bStartedByPlayer);

private:
	UFUNCTION(Server, Reliable) void ServerPerform(EMT2Emotion Emotion, AMT2PlayerCharacter* Partner);
	UFUNCTION(Server, Reliable) void ServerAllow(AMT2PlayerCharacter* Other);
	UFUNCTION(NetMulticast, Reliable) void MulticastPerform(EMT2Emotion Emotion, AMT2PlayerCharacter* Partner, float Yaw);

	AMT2PlayerCharacter* GetPlayer() const;
	bool CanPartnerWith(const FMT2EmotionDefinition& Emotion, AMT2PlayerCharacter& Partner, FText& OutReason) const;
	void Hold(float Seconds);
	void Release();
	void Play(UAnimSequence* Animation);
	void PlaySound(EMT2Emotion Emotion);

	UPROPERTY(Replicated)
	bool bHeld = false;

	// Players who may involve this one in their emotions.
	TSet<TWeakObjectPtr<const AMT2PlayerCharacter>> AllowedPlayers;
	double LastEmotionTime = -1000.0;
	TWeakObjectPtr<UAnimMontage> Montage;
	FTimerHandle HoldTimer;
	FTimerHandle SoundTimer;
};
