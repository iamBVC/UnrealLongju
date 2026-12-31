/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "CoreMinimal.h"
#include "Particles/ParticleModule.h"
#include "MT2ParticleModuleLegacyEffect.generated.h"

/** A curve of the original effect script: x is the time, y the value. Linear, clamped at both ends. */
USTRUCT(BlueprintType)
struct METIN2_API FMT2EffectCurve
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Curve")
	TArray<FVector2f> Keys;

	/** An empty curve is worth Default. */
	float Evaluate(float Time, float Default = 0.0f) const;
};

/** One point of the path an effect element follows. */
USTRUCT(BlueprintType)
struct METIN2_API FMT2EffectPathPoint
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Path")
	float Time = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Path")
	FVector3f Position = FVector3f::ZeroVector;

	/** Relative to Position; only used when bCurved. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Path")
	FVector3f ControlPoint = FVector3f::ZeroVector;

	/** The way from this point to the next one is a Bezier curve rather than a straight line. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Path")
	bool bCurved = false;
};

UENUM(BlueprintType)
enum class EMT2EffectShape : uint8 { Point, Ellipse, Square, Sphere };

UENUM(BlueprintType)
enum class EMT2EffectSpread : uint8 { Free, Outwards, Inwards };

UENUM(BlueprintType)
enum class EMT2EffectBillboard : uint8 { None, All, Upright, Lying, TwoFaces, ThreeFaces };

UENUM(BlueprintType)
enum class EMT2EffectSpin : uint8 { None, Curve, Clockwise, CounterClockwise, RandomDirection };

UENUM(BlueprintType)
enum class EMT2EffectFrames : uint8 { None, Forwards, Backwards, RandomFrame, RandomDirection };

/**
 * Runs one element of an original Metin2 effect inside a Cascade emitter, with the original rules.
 *
 * The values are the ones of the .mse script, in the original axes (x mirrored, -Y forwards); the module turns
 * them into Unreal's. It decides how many particles appear, where, and everything they do afterwards, so the
 * emitter needs no other module than a dynamic parameter one, through which the material gets the rotation, the
 * texture frame and the direction of travel.
 */
UCLASS(EditInlineNew, HideCategories = (Object), meta = (DisplayName = "Metin2 Effect Element"))
class METIN2_API UMT2ParticleModuleLegacyEffect : public UParticleModule
{
	GENERATED_BODY()

public:
	UMT2ParticleModuleLegacyEffect(const FObjectInitializer& ObjectInitializer);

	/** How far one frame of the original client went: a few of its rules work per frame. */
	static constexpr float ClientFrameSeconds = 1.0f / 60.0f;
	/** The face of a many-sided sprite is sent to the material together with the texture frame. */
	static constexpr float FaceStride = 1024.0f;

	/** The emitter's own spawn module must have this rate; the module then sets the exact amount every tick. */
	static constexpr float CarrierSpawnRate = 0.1f;

	int32 GetFaceCount() const;

	UPROPERTY(EditAnywhere, Category = "Element")
	bool bMesh = false;

	UPROPERTY(EditAnywhere, Category = "Element")
	float StartTime = 0.0f;

	/** In seconds of the element, not of a particle. */
	UPROPERTY(EditAnywhere, Category = "Element")
	TArray<FMT2EffectPathPoint> Path;

	UPROPERTY(EditAnywhere, Category = "Emitter")
	int32 MaxParticles = 0;

	UPROPERTY(EditAnywhere, Category = "Emitter")
	float CycleLength = 0.05f;

	UPROPERTY(EditAnywhere, Category = "Emitter")
	bool bLoop = false;

	/** Zero repeats for ever. */
	UPROPERTY(EditAnywhere, Category = "Emitter")
	int32 LoopCount = 0;

	UPROPERTY(EditAnywhere, Category = "Emitter")
	EMT2EffectShape Shape = EMT2EffectShape::Point;

	UPROPERTY(EditAnywhere, Category = "Emitter")
	EMT2EffectSpread Spread = EMT2EffectSpread::Free;

	UPROPERTY(EditAnywhere, Category = "Emitter")
	bool bEmitFromEdge = false;

	UPROPERTY(EditAnywhere, Category = "Emitter")
	FVector3f EmittingSize = FVector3f::ZeroVector;

	UPROPERTY(EditAnywhere, Category = "Emitter")
	float EmittingRadius = 0.0f;

	/** Random part of the direction of travel. */
	UPROPERTY(EditAnywhere, Category = "Emitter")
	FVector3f RandomDirection = FVector3f::ZeroVector;

	UPROPERTY(EditAnywhere, Category = "Emitter")
	FMT2EffectCurve EmittingSizeCurve;

	/** Degrees per original frame around the place where the particle was born. */
	UPROPERTY(EditAnywhere, Category = "Emitter")
	FMT2EffectCurve AngularVelocity;

	UPROPERTY(EditAnywhere, Category = "Emitter")
	FMT2EffectCurve DirectionX;

	UPROPERTY(EditAnywhere, Category = "Emitter")
	FMT2EffectCurve DirectionY;

	UPROPERTY(EditAnywhere, Category = "Emitter")
	FMT2EffectCurve DirectionZ;

	UPROPERTY(EditAnywhere, Category = "Emitter")
	FMT2EffectCurve Velocity;

	UPROPERTY(EditAnywhere, Category = "Emitter")
	FMT2EffectCurve ParticlesPerSecond;

	UPROPERTY(EditAnywhere, Category = "Emitter")
	FMT2EffectCurve LifeTime;

	/** Half the height of the sprite. */
	UPROPERTY(EditAnywhere, Category = "Emitter")
	FMT2EffectCurve HalfSizeX;

	/** Half the width of the sprite. */
	UPROPERTY(EditAnywhere, Category = "Emitter")
	FMT2EffectCurve HalfSizeY;

	UPROPERTY(EditAnywhere, Category = "Particle")
	EMT2EffectBillboard Billboard = EMT2EffectBillboard::All;

	UPROPERTY(EditAnywhere, Category = "Particle")
	EMT2EffectSpin Spin = EMT2EffectSpin::None;

	/** Degrees per second. */
	UPROPERTY(EditAnywhere, Category = "Particle")
	float SpinSpeed = 0.0f;

	UPROPERTY(EditAnywhere, Category = "Particle")
	FVector2f StartRotation = FVector2f::ZeroVector;

	/** The sprite points along its travel and grows with its speed. */
	UPROPERTY(EditAnywhere, Category = "Particle")
	bool bStretch = false;

	UPROPERTY(EditAnywhere, Category = "Particle")
	EMT2EffectFrames FrameMode = EMT2EffectFrames::None;

	UPROPERTY(EditAnywhere, Category = "Particle")
	int32 FrameCount = 1;

	UPROPERTY(EditAnywhere, Category = "Particle")
	float FrameDelay = 0.02f;

	UPROPERTY(EditAnywhere, Category = "Particle")
	bool bRandomStartFrame = false;

	/** From here on the times are the elapsed share of the particle's life. */
	UPROPERTY(EditAnywhere, Category = "Particle")
	FMT2EffectCurve Gravity;

	UPROPERTY(EditAnywhere, Category = "Particle")
	FMT2EffectCurve AirResistance;

	UPROPERTY(EditAnywhere, Category = "Particle")
	FMT2EffectCurve ScaleX;

	UPROPERTY(EditAnywhere, Category = "Particle")
	FMT2EffectCurve ScaleY;

	UPROPERTY(EditAnywhere, Category = "Particle")
	FMT2EffectCurve Red;

	UPROPERTY(EditAnywhere, Category = "Particle")
	FMT2EffectCurve Green;

	UPROPERTY(EditAnywhere, Category = "Particle")
	FMT2EffectCurve Blue;

	/** For meshes in seconds since the element started. */
	UPROPERTY(EditAnywhere, Category = "Particle")
	FMT2EffectCurve Alpha;

	UPROPERTY(EditAnywhere, Category = "Particle")
	FMT2EffectCurve SpinCurve;

	/** Opacity of every frame of the mesh animation; also tells how many there are. */
	UPROPERTY(EditAnywhere, Category = "Mesh")
	TArray<float> MeshFrameOpacity;

	UPROPERTY(EditAnywhere, Category = "Mesh")
	float MeshFrameDelay = 0.02f;

	UPROPERTY(EditAnywhere, Category = "Mesh")
	bool bLoopMesh = false;

	UPROPERTY(EditAnywhere, Category = "Mesh")
	int32 MeshLoopCount = 0;

	UPROPERTY(EditAnywhere, Category = "Mesh")
	bool bLoopTexture = false;

	/** The mesh stays hidden until its animation reaches this frame. */
	UPROPERTY(EditAnywhere, Category = "Mesh")
	int32 FirstVisibleMeshFrame = 0;

	UPROPERTY(EditAnywhere, Category = "Mesh")
	FLinearColor MeshColor = FLinearColor::White;

	virtual void Spawn(const FSpawnContext& Context) override;
	virtual void Update(const FUpdateContext& Context) override;
	virtual uint32 RequiredBytes(UParticleModuleTypeDataBase* TypeData) override;
	virtual uint32 RequiredBytesPerInstance() override;
	virtual uint32 PrepPerInstanceBlock(FParticleEmitterInstance* Owner, void* InstData) override;

private:
	int32 CountNewParticles(const FUpdateContext& Context, struct FMT2LegacyEmitterState& State) const;
	FVector3f EvaluatePath(float Time) const;
	void SpawnMesh(const FSpawnContext& Context);
	void UpdateMesh(const FUpdateContext& Context, bool bStopped);
	void SetSpriteAppearance(const FContext& Context, struct FBaseParticle& Particle,
		const struct FMT2LegacyParticle& State, float LifeShare) const;
	void WriteMaterialValues(const FContext& Context, struct FBaseParticle& Particle, float First, float Frame,
		const FVector3f& Direction) const;
};
