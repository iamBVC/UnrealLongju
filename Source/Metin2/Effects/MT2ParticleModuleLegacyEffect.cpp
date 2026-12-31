/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "Effects/MT2ParticleModuleLegacyEffect.h"

#include "ParticleEmitterInstances.h"
#include "ParticleHelper.h"
#include "Particles/ParticleLODLevel.h"
#include "Particles/ParticleModuleRequired.h"

/** What a sprite remembers besides Cascade's own data. */
struct FMT2LegacyParticle
{
	FVector StartLocation;
	FVector3f Velocity;
	/** Way made in the last frame of the original client. */
	FVector3f Step;
	FVector2f HalfSize;
	float Age;
	float Life;
	float Rotation;
	float SpinSpeed;
	float FrameTime;
	int32 Frame;
	int32 Face;
	int32 Seed;
	EMT2EffectFrames FrameMode;
};

static constexpr int32 MT2EffectStepsPerTick = 12;

/** The original's frame counter: the first frame lasts one delay, and the animation may repeat. */
struct FMT2LegacyFrameCounter
{
	float Remaining = 0.0f;
	int32 Frame = 0;
	int32 LoopsLeft = 0;
	bool bActive = true;

	void Advance(float DeltaTime, float Delay, int32 Count, bool bLoop)
	{
		Remaining -= DeltaTime;
		for (int32 Step = 0; Step < 20 && Remaining < 0.0f && bActive; ++Step)
		{
			Remaining += Delay;
			if (++Frame < Count) { continue; }
			Frame = 0;
			if (bLoop && --LoopsLeft != 0) { LoopsLeft = FMath::Max(LoopsLeft, 0); }
			else { bActive = false; }
		}
	}
};

struct FMT2LegacyEmitterState
{
	float LocalTime = 0.0f;
	float UntilStart = 0.0f;
	float PendingTime = 0.0f;
	float Residue = 0.0f;
	int32 LoopsLeft = 0;
	bool bStarted = false;
	bool bFinished = false;
	bool bMeshShown = false;
	/** What was left in the emitter's counter; Cascade changes it only while the effect may still spawn. */
	float OrderedParticles = -1.0f;
	int32 StepCount = 0;
	int32 StepIndex = 0;
	float StepTimes[MT2EffectStepsPerTick] = {};
	int32 StepParticles[MT2EffectStepsPerTick] = {};
	int32 NextFace = 0;
	int32 LastSeed = 0;
	FRandomStream Random;
	FMT2LegacyFrameCounter Mesh;
	FMT2LegacyFrameCounter Texture;
};

namespace
{
	/** The original world is right-handed: everything read from it is mirrored along X. */
	FVector3f Mirror(const FVector3f& Value) { return FVector3f(-Value.X, Value.Y, Value.Z); }

	FVector3f ToWorldAxes(const FMatrix& Matrix, const FVector3f& Value)
	{
		return FVector3f(FVector(Matrix.TransformVector(FVector(Value))));
	}

	FVector2f PackDirection(FVector3f Direction)
	{
		Direction /= FMath::Max(FMath::Abs(Direction.X) + FMath::Abs(Direction.Y) + FMath::Abs(Direction.Z), UE_SMALL_NUMBER);
		if (Direction.Z >= 0.0f) { return FVector2f(Direction.X, Direction.Y); }
		return FVector2f((1.0f - FMath::Abs(Direction.Y)) * (Direction.X >= 0.0f ? 1.0f : -1.0f),
			(1.0f - FMath::Abs(Direction.X)) * (Direction.Y >= 0.0f ? 1.0f : -1.0f));
	}

	FMT2LegacyEmitterState* StateOf(FParticleEmitterInstance& Owner, UParticleModule* Module)
	{
		return reinterpret_cast<FMT2LegacyEmitterState*>(Owner.GetModuleInstanceData(Module));
	}
}

float FMT2EffectCurve::Evaluate(float Time, float Default) const
{
	if (Keys.IsEmpty()) { return Default; }
	if (Time <= Keys[0].X) { return Keys[0].Y; }
	for (int32 Index = 1; Index < Keys.Num(); ++Index)
	{
		if (Time < Keys[Index].X)
		{
			const FVector2f& From = Keys[Index - 1];
			return FMath::Lerp(From.Y, Keys[Index].Y, (Time - From.X) / FMath::Max(Keys[Index].X - From.X, UE_SMALL_NUMBER));
		}
	}
	return Keys.Last().Y;
}

UMT2ParticleModuleLegacyEffect::UMT2ParticleModuleLegacyEffect(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bSpawnModule = true;
	bUpdateModule = true;
}

int32 UMT2ParticleModuleLegacyEffect::GetFaceCount() const
{
	return bMesh ? 1 : Billboard == EMT2EffectBillboard::TwoFaces ? 2 : Billboard == EMT2EffectBillboard::ThreeFaces ? 3 : 1;
}

FVector3f UMT2ParticleModuleLegacyEffect::EvaluatePath(float Time) const
{
	if (Path.IsEmpty()) { return FVector3f::ZeroVector; }
	if (Time <= Path[0].Time) { return Path[0].Position; }
	for (int32 Index = 1; Index < Path.Num(); ++Index)
	{
		if (Time >= Path[Index].Time) { continue; }
		const FMT2EffectPathPoint& From = Path[Index - 1];
		const FMT2EffectPathPoint& To = Path[Index];
		const float T = (Time - From.Time) / FMath::Max(To.Time - From.Time, UE_SMALL_NUMBER);
		if (!From.bCurved) { return FMath::Lerp(From.Position, To.Position, T); }
		const float Rest = 1.0f - T;
		return From.Position * Rest * Rest + (From.Position + From.ControlPoint) * 2.0f * T * Rest + To.Position * T * T;
	}
	return Path.Last().Position;
}

uint32 UMT2ParticleModuleLegacyEffect::RequiredBytes(UParticleModuleTypeDataBase* TypeData)
{
	return sizeof(FMT2LegacyParticle);
}

uint32 UMT2ParticleModuleLegacyEffect::RequiredBytesPerInstance()
{
	return sizeof(FMT2LegacyEmitterState);
}

uint32 UMT2ParticleModuleLegacyEffect::PrepPerInstanceBlock(FParticleEmitterInstance* Owner, void* InstData)
{
	FMT2LegacyEmitterState* State = new (InstData) FMT2LegacyEmitterState();
	State->UntilStart = StartTime;
	State->LoopsLeft = LoopCount;
	State->Random.Initialize(FMath::Rand());
	State->Mesh.Remaining = MeshFrameDelay;
	State->Mesh.LoopsLeft = MeshLoopCount;
	State->Texture.Remaining = FrameDelay;
	return 0;
}

int32 UMT2ParticleModuleLegacyEffect::CountNewParticles(const FUpdateContext& Context, FMT2LegacyEmitterState& State) const
{
	State.StepCount = 0;
	State.StepIndex = 0;
	int32 Wanted = 0;
	if (bMesh)
	{
		if (!State.bStarted)
		{
			State.UntilStart -= Context.DeltaTime;
			State.bStarted = StartTime <= 0.0f || State.UntilStart <= 0.0f;
		}
		if (State.bStarted && !State.bMeshShown)
		{
			State.bMeshShown = true;
			Wanted = 1;
		}
	}
	else
	{
		// The number of particles is counted in the original's frames, or short bursts would give another amount.
		const int32 Faces = GetFaceCount();
		// Those whose life ends in this tick already make room for new ones.
		int32 Alive = 0;
		for (int32 Index = 0; Index < Context.Owner.ActiveParticles; ++Index)
		{
			const auto& Particle = *reinterpret_cast<const FMT2LegacyParticle*>(Context.Owner.ParticleData +
				Context.Owner.ParticleStride * Context.Owner.ParticleIndices[Index] + Context.Offset);
			Alive += Particle.Age + Context.DeltaTime <= Particle.Life ? 1 : 0;
		}
		Alive /= Faces;
		State.PendingTime = FMath::Min(State.PendingTime + Context.DeltaTime, ClientFrameSeconds * MT2EffectStepsPerTick);
		while (State.PendingTime >= ClientFrameSeconds)
		{
			State.PendingTime -= ClientFrameSeconds;
			if (!State.bStarted)
			{
				State.bStarted = State.UntilStart <= 0.0f;
				State.UntilStart -= ClientFrameSeconds;
				if (!State.bStarted) { continue; }
			}
			State.LocalTime += ClientFrameSeconds;
			if (!State.bFinished && State.LocalTime >= CycleLength)
			{
				if (bLoop && --State.LoopsLeft != 0)
				{
					State.LoopsLeft = FMath::Max(State.LoopsLeft, 0);
					State.LocalTime -= CycleLength;
				}
				else { State.bFinished = true; }
			}
			if (State.bFinished) { continue; }
			const float Exact = ParticlesPerSecond.Evaluate(State.LocalTime) * ClientFrameSeconds + State.Residue;
			int32 Count = FMath::Max(0, FMath::TruncToInt(Exact));
			State.Residue = Exact - FMath::TruncToInt(Exact);
			Count = FMath::Min(Count, MaxParticles - Alive);
			if (Count <= 0 || LifeTime.Evaluate(State.LocalTime) <= 0.0f || State.StepCount >= MT2EffectStepsPerTick) { continue; }
			State.StepTimes[State.StepCount] = State.LocalTime;
			State.StepParticles[State.StepCount++] = Count * Faces;
			Alive += Count;
			Wanted += Count * Faces;
		}
	}
	return Wanted;
}

void UMT2ParticleModuleLegacyEffect::Spawn(const FSpawnContext& Context)
{
	if (bMesh) { SpawnMesh(Context); return; }
	FMT2LegacyEmitterState* Emitter = StateOf(Context.Owner, this);
	if (!Emitter) { return; }
	SPAWN_INIT;
	PARTICLE_ELEMENT(FMT2LegacyParticle, State);

	while (Emitter->StepIndex < Emitter->StepCount - 1 && Emitter->StepParticles[Emitter->StepIndex] <= 0) { ++Emitter->StepIndex; }
	--Emitter->StepParticles[Emitter->StepIndex];
	const float Time = Emitter->StepTimes[Emitter->StepIndex];

	// All faces of a many-sided sprite are one particle of the original and share its dice.
	// Mixed, because a stream started from the next number of another one would repeat its numbers.
	if (Emitter->NextFace == 0) { Emitter->LastSeed = static_cast<int32>(MurmurFinalize32(Emitter->Random.GetUnsignedInt())); }
	State.Face = Emitter->NextFace;
	Emitter->NextFace = (Emitter->NextFace + 1) % GetFaceCount();
	FRandomStream Random(Emitter->LastSeed);

	const FMatrix& ToSimulation = Context.Owner.EmitterToSimulation;
	const bool bAttached = Context.Owner.CurrentLODLevel->RequiredModule->bUseLocalSpace;
	const float GrownSize = EmittingSizeCurve.Evaluate(Time);
	FVector3f Offset = FVector3f::ZeroVector;
	if (Shape == EMT2EffectShape::Square)
	{
		for (int32 Axis = 0; Axis < 3; ++Axis)
		{
			Offset[Axis] = Random.FRandRange(-0.5f, 0.5f) * EmittingSize[Axis] + GrownSize;
		}
	}
	else if (Shape != EMT2EffectShape::Point)
	{
		Offset = FVector3f(Random.FRandRange(-1.0f, 1.0f), Random.FRandRange(-1.0f, 1.0f),
			Shape == EMT2EffectShape::Sphere ? Random.FRandRange(-1.0f, 1.0f) : 0.0f).GetSafeNormal();
		Offset *= (bEmitFromEdge ? EmittingRadius : Random.FRandRange(0.0f, EmittingRadius)) + GrownSize;
	}
	const FVector3f Center = EvaluatePath(Time);
	Particle.Location += FVector(ToWorldAxes(ToSimulation, Mirror(Center + Offset)));
	State.StartLocation = ToSimulation.TransformPosition(FVector(Mirror(Center)));

	FVector3f Travel = FVector3f::ZeroVector;
	if (Spread == EMT2EffectSpread::Outwards && Shape == EMT2EffectShape::Point)
	{
		Travel = FVector3f(Random.FRandRange(-100.0f, 100.0f), Random.FRandRange(-100.0f, 100.0f), Random.FRandRange(-100.0f, 100.0f));
	}
	else if (Spread != EMT2EffectSpread::Free)
	{
		Travel = ToWorldAxes(ToSimulation, Mirror(Offset)).GetSafeNormal() *
			(Spread == EMT2EffectSpread::Outwards ? 100.0f : -100.0f);
	}
	Travel += ToWorldAxes(ToSimulation, Mirror(FVector3f(
		DirectionX.Evaluate(Time), DirectionY.Evaluate(Time), DirectionZ.Evaluate(Time))));
	// The random part follows the world's axes even when the effect is turned, as in the original.
	for (int32 Axis = 0; Axis < 3; ++Axis)
	{
		if (RandomDirection[Axis] > 0.0f) { Travel[Axis] += Random.FRandRange(-500.0f, 500.0f) * RandomDirection[Axis]; }
	}
	State.Velocity = Travel * Velocity.Evaluate(Time);
	State.Step = State.Velocity * ClientFrameSeconds;

	State.Life = LifeTime.Evaluate(Time);
	State.Age = 0.0f;
	State.HalfSize = FVector2f(HalfSizeX.Evaluate(Time), HalfSizeY.Evaluate(Time));
	State.Rotation = Random.FRandRange(StartRotation.X, StartRotation.Y);
	if (Billboard == EMT2EffectBillboard::Lying)
	{
		const FMatrix World = ToSimulation * Context.Owner.SimulationToWorld;
		State.Rotation += FMath::RadiansToDegrees(FMath::Atan2(World.M[0][1], World.M[1][1]));
	}
	State.SpinSpeed = Spin == EMT2EffectSpin::Clockwise ? SpinSpeed : Spin == EMT2EffectSpin::CounterClockwise ? -SpinSpeed
		: Spin == EMT2EffectSpin::RandomDirection ? (Random.FRand() < 0.5f ? SpinSpeed : -SpinSpeed) : 0.0f;

	State.Frame = 0;
	State.FrameTime = FrameDelay;
	State.FrameMode = FrameMode;
	if (FrameCount > 1)
	{
		if (FrameMode == EMT2EffectFrames::RandomDirection)
		{
			State.FrameMode = Random.FRand() < 0.5f ? EMT2EffectFrames::Forwards : EMT2EffectFrames::Backwards;
			State.Frame = State.FrameMode == EMT2EffectFrames::Forwards ? 0 : FrameCount - 1;
		}
		if (bRandomStartFrame) { State.Frame = Random.RandRange(0, FrameCount - 1); }
	}
	State.Seed = static_cast<int32>(Random.GetUnsignedInt());
	Particle.RelativeTime = 0.0f;
	Particle.OneOverMaxLifetime = 1.0f / FMath::Max(State.Life, UE_KINDA_SMALL_NUMBER);
	SetSpriteAppearance(Context, Particle, State, 0.0f);
}

void UMT2ParticleModuleLegacyEffect::Update(const FUpdateContext& Context)
{
	FMT2LegacyEmitterState* Emitter = StateOf(Context.Owner, this);
	if (!Emitter || Context.DeltaTime <= 0.0f) { return; }
	// Cascade spawns the whole part of this counter right after the modules were updated, which lets the element
	// decide the exact number of new particles.
	const bool bStopped = Context.Owner.SpawnFraction == Emitter->OrderedParticles;
	Emitter->OrderedParticles = CountNewParticles(Context, *Emitter) + 0.01f;
	Context.Owner.SpawnFraction = Emitter->OrderedParticles;
	if (bMesh) { UpdateMesh(Context, bStopped); return; }
	const float ClientFrames = Context.DeltaTime / ClientFrameSeconds;
	const float Turn = FMath::DegreesToRadians(AngularVelocity.Evaluate(Emitter->LocalTime)) * ClientFrames;
	const float TurnCos = FMath::Cos(Turn);
	const float TurnSin = FMath::Sin(Turn);

	BEGIN_UPDATE_LOOP;
		PARTICLE_ELEMENT(FMT2LegacyParticle, State);
		State.Age += DeltaTime;
		const float LifeShare = State.Age / FMath::Max(State.Life, UE_KINDA_SMALL_NUMBER);
		if (LifeShare > 1.0f)
		{
			// Cascade removes it at the next tick; the original no longer draws it now.
			Particle.RelativeTime = 1.1f;
			Particle.Size = FVector3f::ZeroVector;
			Particle.Color = FLinearColor::Transparent;
			CONTINUE_UPDATE_LOOP;
		}
		if (Spin == EMT2EffectSpin::Curve) { State.SpinSpeed = SpinCurve.Evaluate(LifeShare); }
		State.Rotation += State.SpinSpeed * DeltaTime;
		if (FrameCount > 1 && FrameDelay > 1e-6f && State.FrameMode != EMT2EffectFrames::None)
		{
			State.FrameTime -= DeltaTime;
			const int32 Passed = State.FrameTime < 0.0f ? FMath::CeilToInt(-State.FrameTime / FrameDelay) : 0;
			State.FrameTime += Passed * FrameDelay;
			if (Passed > 0 && State.FrameMode == EMT2EffectFrames::RandomFrame)
			{
				FRandomStream Random(State.Seed);
				State.Frame = Random.RandRange(0, FrameCount - 1);
				State.Seed = static_cast<int32>(Random.GetUnsignedInt());
			}
			else if (Passed > 0)
			{
				const int32 Moved = State.FrameMode == EMT2EffectFrames::Forwards ? Passed : -Passed;
				State.Frame = ((State.Frame + Moved) % FrameCount + FrameCount) % FrameCount;
			}
		}
		State.Velocity.Z -= Gravity.Evaluate(LifeShare) * DeltaTime;
		if (!AirResistance.Keys.IsEmpty())
		{
			State.Velocity *= FMath::Pow(FMath::Max(1.0f - AirResistance.Evaluate(LifeShare), 0.0f), ClientFrames);
		}
		const FVector Before = Particle.Location;
		Particle.Location += FVector(State.Velocity * DeltaTime);
		if (Turn != 0.0f)
		{
			const FVector Arm = Particle.Location - State.StartLocation;
			Particle.Location.X = State.StartLocation.X + Arm.X * TurnCos - Arm.Y * TurnSin;
			Particle.Location.Y = State.StartLocation.Y + Arm.X * TurnSin + Arm.Y * TurnCos;
		}
		State.Step = FVector3f(Particle.Location - Before) / ClientFrames;
		SetSpriteAppearance(Context, Particle, State, LifeShare);
	END_UPDATE_LOOP;
}

void UMT2ParticleModuleLegacyEffect::SetSpriteAppearance(const FContext& Context, FBaseParticle& Particle,
	const FMT2LegacyParticle& State, float LifeShare) const
{
	const FVector3f Step = ToWorldAxes(Context.Owner.SimulationToWorld, State.Step);
	const float Stretch = bStretch ? 1.0f + FMath::Loge(1.0f + Step.Size()) : 1.0f;
	Particle.Size = FVector3f(2.0f * State.HalfSize.Y * ScaleY.Evaluate(LifeShare) * Stretch,
		2.0f * State.HalfSize.X * ScaleX.Evaluate(LifeShare), 1.0f);
	Particle.BaseSize = Particle.Size;
	Particle.Color = FLinearColor(FMath::Clamp(Red.Evaluate(LifeShare), 0.0f, 1.0f), FMath::Clamp(Green.Evaluate(LifeShare), 0.0f, 1.0f),
		FMath::Clamp(Blue.Evaluate(LifeShare), 0.0f, 1.0f), FMath::Clamp(Alpha.Evaluate(LifeShare), 0.0f, 1.0f));
	Particle.BaseColor = Particle.Color;

	float Rotation = State.Rotation;
	const bool bUpright = Billboard == EMT2EffectBillboard::Upright || GetFaceCount() > 1;
	// An upright sprite that never turned has its picture lying on its side in the original.
	if (bUpright && Rotation == 0.0f) { Rotation = -90.0f; }
	WriteMaterialValues(Context, Particle, FMath::DegreesToRadians(FMath::Fmod(Rotation, 360.0f)), State.Frame + State.Face * FaceStride,
		Step.IsNearlyZero(UE_KINDA_SMALL_NUMBER) ? FVector3f::UpVector : Step);
}

void UMT2ParticleModuleLegacyEffect::WriteMaterialValues(const FContext& Context, FBaseParticle& Particle,
	float First, float Frame, const FVector3f& Direction) const
{
	const int32 DataOffset = Context.Owner.DynamicParameterDataOffset;
	if (DataOffset <= 0) { return; }
	auto& Values = *reinterpret_cast<FEmitterDynamicParameterPayload*>(reinterpret_cast<uint8*>(&Particle) + DataOffset);
	const FVector2f Packed = PackDirection(Direction);
	Values.DynamicParameterValue[0] = First;
	Values.DynamicParameterValue[1] = Frame;
	Values.DynamicParameterValue[2] = Packed.X;
	Values.DynamicParameterValue[3] = Packed.Y;
}

void UMT2ParticleModuleLegacyEffect::SpawnMesh(const FSpawnContext& Context)
{
	SPAWN_INIT;
	Particle.RelativeTime = 0.0f;
	Particle.OneOverMaxLifetime = 0.0f;
	Particle.Size = Particle.BaseSize = FVector3f::OneVector;
	Particle.Location = FVector(Mirror(EvaluatePath(0.0f)));
	const bool bVisible = FirstVisibleMeshFrame <= 0;
	Particle.Color = MeshColor;
	Particle.Color.A = bVisible ? FMath::Clamp(Alpha.Evaluate(0.0f, 1.0f) * (MeshFrameOpacity.IsEmpty() ? 1.0f : MeshFrameOpacity[0]), 0.0f, 1.0f) : 0.0f;
	Particle.BaseColor = Particle.Color;
	WriteMaterialValues(Context, Particle, 0.0f, 0.0f, FVector3f(0.0f, -1.0f, 0.0f));
}

void UMT2ParticleModuleLegacyEffect::UpdateMesh(const FUpdateContext& Context, bool bStopped)
{
	FMT2LegacyEmitterState* Emitter = StateOf(Context.Owner, this);
	if (!Emitter || Context.Owner.ActiveParticles == 0) { return; }
	const float Previous = Emitter->LocalTime;
	Emitter->LocalTime += Context.DeltaTime;
	const int32 MeshFrames = FMath::Max(1, MeshFrameOpacity.Num());
	if (Emitter->Mesh.bActive) { Emitter->Mesh.Advance(Context.DeltaTime, MeshFrameDelay, MeshFrames, bLoopMesh); }
	const bool bTextureRuns = Emitter->Mesh.Frame >= FirstVisibleMeshFrame && Emitter->Texture.bActive;
	if (Emitter->Mesh.bActive && bTextureRuns)
	{
		Emitter->Texture.Advance(Context.DeltaTime, FrameDelay, FMath::Max(1, FrameCount), bLoopTexture);
	}
	const bool bOver = bStopped || !Emitter->Mesh.bActive || !Emitter->Texture.bActive;
	const bool bVisible = !bOver && Emitter->Mesh.Frame >= FirstVisibleMeshFrame;
	const FVector3f Place = EvaluatePath(Emitter->LocalTime);
	FVector3f Direction = Place - EvaluatePath(Previous);
	Direction = Direction.SizeSquared() > 0.001f ? Mirror(Direction) : FVector3f(0.0f, -1.0f, 0.0f);

	BEGIN_UPDATE_LOOP;
		Particle.RelativeTime = bOver ? 1.1f : 0.0f;
		Particle.Location = FVector(Mirror(Place));
		Particle.Color = MeshColor;
		Particle.Color.A = bVisible ? FMath::Clamp(Alpha.Evaluate(Emitter->LocalTime, 1.0f) *
			(MeshFrameOpacity.IsValidIndex(Emitter->Mesh.Frame) ? MeshFrameOpacity[Emitter->Mesh.Frame] : 1.0f), 0.0f, 1.0f) : 0.0f;
		WriteMaterialValues(Context, Particle, static_cast<float>(Emitter->Mesh.Frame),
			static_cast<float>(Emitter->Texture.Frame), Direction);
		Particle.Size = bVisible ? Particle.BaseSize : FVector3f(UE_KINDA_SMALL_NUMBER);
	END_UPDATE_LOOP;
}
