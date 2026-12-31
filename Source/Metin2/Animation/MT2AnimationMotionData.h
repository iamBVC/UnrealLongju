/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "CoreMinimal.h"
#include "Engine/AssetUserData.h"
#include "Animation/MT2MotionTypes.h"
#include "MT2AnimationMotionData.generated.h"

class UParticleSystem;

USTRUCT(BlueprintType)
struct METIN2_API FMT2MotionAttackEvent
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MT2 Motion|Attack")
	float TimeSeconds = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MT2 Motion|Attack")
	float EndTimeSeconds = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MT2 Motion|Attack")
	float ExternalForce = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MT2 Motion|Attack")
	EMT2MotionHittingType HittingType = EMT2MotionHittingType::None;
	bool operator==(const FMT2MotionAttackEvent& Other) const
	{
		return TimeSeconds == Other.TimeSeconds && EndTimeSeconds == Other.EndTimeSeconds &&
			ExternalForce == Other.ExternalForce && HittingType == Other.HittingType;
	}
};

USTRUCT(BlueprintType)
struct METIN2_API FMT2MotionEffectEvent
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MT2 Motion|Effects", meta = (Units = "s"))
	float TimeSeconds = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MT2 Motion|Effects")
	TSoftObjectPtr<UParticleSystem> Effect;

	// Converted from the source client's -Y-forward basis into UE local coordinates.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MT2 Motion|Effects")
	FVector RelativeLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MT2 Motion|Effects")
	FName BoneName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MT2 Motion|Effects")
	bool bIndependent = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MT2 Motion|Effects")
	bool bAttach = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MT2 Motion|Effects")
	bool bFollow = false;

	/** Shown on the target of the skill instead of on the one who uses it (original event type 10). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MT2 Motion|Effects")
	bool bOnTarget = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MT2 Motion|Effects")
	FString SourceEffectPath;
};

// Runtime copy of the combo timing authored in the source .msa file and of the movement stored in the
// .gr2 track group. The bone animation itself does not contain it and must never drive UE root motion.
UCLASS(BlueprintType)
class METIN2_API UMT2AnimationMotionData : public UAssetUserData
{
	GENERATED_BODY()

public:
	virtual void Serialize(FArchive& Ar) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MT2 Motion", meta = (Units = "s"))
	float MotionDuration = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MT2 Motion")
	FVector Accumulation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MT2 Motion")
	bool bHasAccumulation = false;

	// .msa AttackingData: how hard this hit shoves the victim. Combo finishers are authored much
	// higher than normal hits (two-hand sword: 3/5/5 then 20 on combo_04). 0 = no push.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MT2 Motion|Attack")
	float ExternalForce = 0.0f;

	// .msa AttackingData HittingType: 1 = blow/knockback hit, 2 = normal hit.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MT2 Motion|Attack")
	EMT2MotionHittingType HittingType = EMT2MotionHittingType::None;

	// Seconds into the motion at which each attack lands, one per .msa MotionEventType 4
	// (SPECIAL_ATTACKING) event's StartingTime. Empty for non-attack motions (buffs). More than one
	// entry = a multi-hit skill (e.g. Samyeon's three slashes). See
	// Docs/OldGameResearch/SkillSystem.md ("Skill damage timing").
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MT2 Motion|Attack")
	TArray<float> AttackHitTimes;

	// Each normal attack window / SPECIAL_ATTACKING event keeps its own timing and hit data.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MT2 Motion|Attack")
	TArray<FMT2MotionAttackEvent> AttackEvents;

	// Old MotionEventType 1 events, preserving exact start time, attachment bone, local offset,
	// independence and follow behavior from the .msa file.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MT2 Motion|Effects")
	TArray<FMT2MotionEffectEvent> EffectEvents;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MT2 Motion|Combo", meta = (Units = "s"))
	float PreInputTime = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MT2 Motion|Combo", meta = (Units = "s"))
	float DirectInputTime = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MT2 Motion|Combo", meta = (Units = "s"))
	float InputLimitTime = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MT2 Motion|Combo", meta = (Units = "s"))
	float LinkTime = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MT2 Motion|Combo")
	bool bHasComboInputData = false;
	static void ReadKnockbackMetadata(const FString& Script, float& OutForce, EMT2MotionHittingType& OutHittingType);
	static void ReadAttackEvents(const FString& Script, TArray<FMT2MotionAttackEvent>& OutEvents);
};
