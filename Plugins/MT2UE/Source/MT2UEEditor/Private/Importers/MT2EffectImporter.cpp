/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "Importers/MT2EffectImporter.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "Distributions/DistributionFloatConstant.h"
#include "Effects/MT2ParticleModuleLegacyEffect.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "HAL/FileManager.h"
#include "Importers/MT2EffectAssetBuilder.h"
#include "Importers/MT2EffectSourceReader.h"
#include "Importers/MT2TextureImporter.h"
#include "Materials/MaterialInstanceConstant.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Misc/ScopedSlowTask.h"
#include "Modules/ModuleManager.h"
#include "Particles/Parameter/ParticleModuleParameterDynamic.h"
#include "Particles/ParticleLODLevel.h"
#include "Particles/ParticleModule.h"
#include "Particles/ParticleModuleRequired.h"
#include "Particles/ParticleSpriteEmitter.h"
#include "Particles/ParticleSystem.h"
#include "Particles/Spawn/ParticleModuleSpawn.h"
#include "Particles/TypeData/ParticleModuleTypeDataMesh.h"
#include "UObject/Package.h"
#include "UObject/UObjectHash.h"
#include "MT2EffectImporterTests.h"

namespace
{
	FString MakeParticleAssetName(const FMT2AssetRecord& Record)
	{
		const FString BaseName = FMT2AssetScanner::SanitizePackagePathSegment(FPaths::GetBaseFilename(Record.ContentPath));
		return BaseName.StartsWith(TEXT("PS_"), ESearchCase::IgnoreCase) ? BaseName : FString(TEXT("PS_")) + BaseName;
	}

	FString ObjectPathIn(const FString& Folder, const FString& Name) { return Folder / Name + TEXT(".") + Name; }

	FMT2EffectCurve ReadCurve(const FMT2EffectScriptGroup& Group, const TCHAR* Key)
	{
		FMT2EffectCurve Curve;
		if (const TArray<FString>* Texts = Group.Texts(Key))
		{
			for (int32 Index = 0; Index + 1 < Texts->Num(); Index += 2)
			{
				Curve.Keys.Emplace(FCString::Atof(*(*Texts)[Index]), FCString::Atof(*(*Texts)[Index + 1]));
			}
		}
		return Curve;
	}

	TArray<FMT2EffectPathPoint> ReadPath(const FMT2EffectScriptGroup& Element)
	{
		TArray<FMT2EffectPathPoint> Path;
		const TArray<FString>* Texts = Element.Texts(TEXT("timeeventposition"));
		for (int32 Index = 0; Texts && Index + 4 < Texts->Num();)
		{
			auto Vector = [&](int32 At)
			{
				return FVector3f(FCString::Atof(*(*Texts)[At]), FCString::Atof(*(*Texts)[At + 1]), FCString::Atof(*(*Texts)[At + 2]));
			};
			FMT2EffectPathPoint& Point = Path.AddDefaulted_GetRef();
			Point.Time = FCString::Atof(*(*Texts)[Index]);
			Point.bCurved = (*Texts)[Index + 1].Equals(TEXT("MOVING_TYPE_BEZIER_CURVE"), ESearchCase::IgnoreCase);
			Point.Position = Vector(Index + 2);
			Index += 5;
			if (Point.bCurved && Index + 2 < Texts->Num())
			{
				Point.ControlPoint = Vector(Index);
				Index += 3;
			}
		}
		return Path;
	}

	template <typename T>
	T ReadChoice(const FMT2EffectScriptGroup& Group, const TCHAR* Key, T Last)
	{
		const int32 Value = Group.Int(Key);
		return Value >= 0 && Value <= static_cast<int32>(Last) ? static_cast<T>(Value) : static_cast<T>(0);
	}

	/** Everything needed while one effect is turned into assets. */
	struct FEffectBuild
	{
		const FMT2ImportContext& Context;
		const FMT2AssetRecord& Record;
		FMT2ImportResult& Result;
		UParticleSystem* System = nullptr;
		FString Folder;
		FString Stem;
		TMap<FString, UTexture2D*> Textures;

		void Warn(const FString& Text) { Result.AddWarning(Text, Record.AbsolutePath); }

		/** Imports the picture when the project does not have it yet. */
		UTexture2D* Texture(const FString& Reference)
		{
			if (UTexture2D** Known = Textures.Find(Reference)) { return *Known; }
			UTexture2D*& Found = Textures.Add(Reference);
			const FMT2AssetRecord* Source = Context.ScanResult
				? FMT2TextureImporter::FindRecordForReference(*Context.ScanResult, Reference, Record) : nullptr;
			if (!Source)
			{
				Warn(FString::Printf(TEXT("Effect texture reference not found: %s"), *Reference));
				return nullptr;
			}
			const FString ObjectPath = FMT2TextureImporter::BuildObjectPath(Context, *Source);
			if (!FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(ObjectPath)) && Context.bImportReferencedTextures)
			{
				FMT2ImportRequest Request;
				Request.Context = Context;
				Request.Selection.Domain = EMT2ImportDomain::Textures;
				Request.Selection.AssetRecords.Add(*Source);
				Request.MaxItems = 1;
				FMT2ImportResult TextureResult;
				FMT2TextureImporter().Import(Request, TextureResult);
				Result.Messages.Append(TextureResult.Messages);
			}
			Found = LoadObject<UTexture2D>(nullptr, *ObjectPath);
			return Found;
		}

		UMaterialInterface* Material(const FMT2EffectLook& Look, int32 Number)
		{
			FString Error;
			UMaterialInterface* Material = MT2EffectAssets::CreateMaterial(
				ObjectPathIn(Folder, FString::Printf(TEXT("M_PS_%s_%02d"), *Stem, Number)),
				ObjectPathIn(Folder, FString::Printf(TEXT("T_PS_%s_SubUV_%02d"), *Stem, Number)), Look, Error);
			if (!Material) { Warn(Error); }
			return Material;
		}

		/** An emitter holding only the element module and what Cascade needs to run and draw it. */
		void AddEmitter(UMT2ParticleModuleLegacyEffect* Element, UMaterialInterface* EmitterMaterial, bool bLocalSpace, UStaticMesh* Mesh)
		{
			auto* Emitter = NewObject<UParticleSpriteEmitter>(System, NAME_None, RF_Transactional);
			Emitter->EmitterName = FName(*FString::Printf(TEXT("%s_%02d"), *Stem, System->Emitters.Num()));
			Emitter->CreateLODLevel(0, false);
			UParticleLODLevel* Level = Emitter->LODLevels[0];
			UParticleModuleRequired* Required = Level->RequiredModule;
			Required->Material = EmitterMaterial;
			Required->bUseLocalSpace = bLocalSpace;
			Required->ScreenAlignment = PSA_Rectangle;
			Required->SortMode = PSORTMODE_None;
			const bool bEndless = Element->bMesh ? Element->bLoopMesh && Element->MeshLoopCount == 0 && Element->bLoopTexture
				: Element->bLoop && Element->LoopCount == 0;
			Required->EmitterLoops = bEndless ? 0 : 1;
			// The element counts its own time; Cascade only has to wait long enough before calling the effect over.
			Required->EmitterDuration = bEndless ? 1.0f : Element->StartTime + 0.25f
				+ (Element->bMesh ? Element->MeshFrameDelay * FMath::Max(1, Element->MeshFrameOpacity.Num()) * (Element->bLoopMesh ? FMath::Max(1, Element->MeshLoopCount) : 1) : Element->CycleLength * (Element->bLoop ? Element->LoopCount : 1));

			auto* Rate = NewObject<UDistributionFloatConstant>(Level->SpawnModule);
			Rate->Constant = UMT2ParticleModuleLegacyEffect::CarrierSpawnRate;
			Rate->bIsDirty = true;
			Level->SpawnModule->Rate.Distribution = Rate;
			Level->SpawnModule->BurstList.Reset();

			auto* Values = NewObject<UParticleModuleParameterDynamic>(System, NAME_None, RF_Transactional);
			const TCHAR* Names[] = {TEXT("RotationOrMeshFrame"), TEXT("TextureFrame"), TEXT("DirectionX"), TEXT("DirectionY")};
			for (int32 Index = 0; Index < Values->DynamicParams.Num(); ++Index)
			{
				Values->DynamicParams[Index].ParamName = Names[Index];
				Values->DynamicParams[Index].ValueMethod = EDPV_AutoSet;
			}
			Values->UpdateUsageFlags();
			Values->LODValidity = 1;
			Element->LODValidity = 1;
			Level->Modules.Add(Values);
			Level->Modules.Add(Element);
			if (Mesh)
			{
				auto* MeshData = NewObject<UParticleModuleTypeDataMesh>(System, NAME_None, RF_Transactional);
				MeshData->Mesh = Mesh;
				MeshData->bOverrideMaterial = true;
				MeshData->CastShadows = false;
				MeshData->LODValidity = 1;
				Level->TypeDataModule = MeshData;
			}
			Emitter->UpdateModuleLists();
			System->Emitters.Add(Emitter);
			FLODSoloTrack Solo;
			Solo.SoloEnableSetting.Add(true);
			System->SoloTracking.Add(Solo);
		}

		void AddParticles(const FMT2EffectScriptGroup& Group, int32 Number)
		{
			const FMT2EffectScriptGroup* Emitting = Group.Find(TEXT("emitterproperty"));
			const FMT2EffectScriptGroup* Drawing = Group.Find(TEXT("particleproperty"));
			if (!Emitting || !Drawing)
			{
				Warn(FString::Printf(TEXT("Particle element %d is not complete."), Number));
				return;
			}
			FMT2EffectLook Look;
			if (const TArray<FString>* References = Drawing->Texts(TEXT("texturefiles")))
			{
				for (const FString& Reference : *References)
				{
					if (UTexture2D* Frame = Texture(Reference)) { Look.Frames.Add(Frame); }
				}
			}
			if (Look.Frames.IsEmpty())
			{
				Warn(FString::Printf(TEXT("Particle element %d has no picture and is invisible in the original too."), Number));
				return;
			}

			auto* Element = NewObject<UMT2ParticleModuleLegacyEffect>(System, NAME_None, RF_Transactional);
			Element->StartTime = Group.Float(TEXT("starttime"));
			Element->Path = ReadPath(Group);
			Element->MaxParticles = Emitting->Int(TEXT("maxemissioncount"));
			Element->CycleLength = Emitting->Float(TEXT("cyclelength"), 0.05f);
			Element->bLoop = Emitting->Int(TEXT("cycleloopenable")) != 0;
			Element->LoopCount = Emitting->Int(TEXT("loopcount"));
			Element->Shape = ReadChoice(*Emitting, TEXT("emittershape"), EMT2EffectShape::Sphere);
			Element->Spread = ReadChoice(*Emitting, TEXT("emitteradvancedtype"), EMT2EffectSpread::Inwards);
			Element->bEmitFromEdge = Emitting->Int(TEXT("emitteremitfromedgeflag")) != 0;
			Element->EmittingSize = Emitting->Vector(TEXT("emittingsize"));
			Element->EmittingRadius = Emitting->Float(TEXT("emittingradius"));
			Element->RandomDirection = Emitting->Vector(TEXT("emittingdirection"));
			Element->EmittingSizeCurve = ReadCurve(*Emitting, TEXT("timeeventemittingsize"));
			Element->AngularVelocity = ReadCurve(*Emitting, TEXT("timeeventemittingangularvelocity"));
			Element->DirectionX = ReadCurve(*Emitting, TEXT("timeeventemittingdirectionx"));
			Element->DirectionY = ReadCurve(*Emitting, TEXT("timeeventemittingdirectiony"));
			Element->DirectionZ = ReadCurve(*Emitting, TEXT("timeeventemittingdirectionz"));
			Element->Velocity = ReadCurve(*Emitting, TEXT("timeeventemittingvelocity"));
			Element->ParticlesPerSecond = ReadCurve(*Emitting, TEXT("timeeventemissioncountpersecond"));
			Element->LifeTime = ReadCurve(*Emitting, TEXT("timeeventlifetime"));
			Element->HalfSizeX = ReadCurve(*Emitting, TEXT("timeeventsizex"));
			Element->HalfSizeY = ReadCurve(*Emitting, TEXT("timeeventsizey"));

			Element->Billboard = ReadChoice(*Drawing, TEXT("billboardtype"), EMT2EffectBillboard::ThreeFaces);
			Element->Spin = ReadChoice(*Drawing, TEXT("rotationtype"), EMT2EffectSpin::RandomDirection);
			Element->SpinSpeed = Drawing->Float(TEXT("rotationspeed"));
			Element->StartRotation = FVector2f(Drawing->Float(TEXT("rotationrandomstartingbegin")), Drawing->Float(TEXT("rotationrandomstartingend")));
			Element->bStretch = Drawing->Int(TEXT("stretchenable")) != 0;
			Element->FrameMode = ReadChoice(*Drawing, TEXT("texanitype"), EMT2EffectFrames::RandomDirection);
			Element->FrameCount = Look.Frames.Num();
			Element->FrameDelay = Drawing->Float(TEXT("texanidelay"));
			Element->bRandomStartFrame = Drawing->Int(TEXT("texanirandomstartframeenable")) != 0;
			Element->Gravity = ReadCurve(*Drawing, TEXT("timeeventgravity"));
			Element->AirResistance = ReadCurve(*Drawing, TEXT("timeeventairresistance"));
			Element->ScaleX = ReadCurve(*Drawing, TEXT("timeeventscalex"));
			Element->ScaleY = ReadCurve(*Drawing, TEXT("timeeventscaley"));
			Element->Red = ReadCurve(*Drawing, TEXT("timeeventcolorred"));
			Element->Green = ReadCurve(*Drawing, TEXT("timeeventcolorgreen"));
			Element->Blue = ReadCurve(*Drawing, TEXT("timeeventcolorblue"));
			Element->Alpha = ReadCurve(*Drawing, TEXT("timeeventalpha"));
			Element->SpinCurve = ReadCurve(*Drawing, TEXT("timeeventrotation"));

			Look.SourceBlend = Drawing->Int(TEXT("srcblendtype"), 5);
			Look.DestinationBlend = Drawing->Int(TEXT("destblendtype"), 2);
			Look.ColorOperation = Drawing->Int(TEXT("coloroperationtype"), 4);
			Look.Billboard = static_cast<int32>(Element->Billboard);
			Look.bStretch = Element->bStretch;
			AddEmitter(Element, Material(Look, Number), Drawing->Int(TEXT("attachenable")) != 0, nullptr);
		}

		void AddMeshes(const FMT2EffectScriptGroup& Group, int32& Number)
		{
			TArray<FMT2EffectMeshObject> Objects;
			FString Error;
			const FString Filename = FMT2EffectImporter::ResolveMeshFile(Context, Record, Group.Text(TEXT("meshfilename")));
			if (!MT2EffectSource::ReadMesh(Filename, Objects, Error)) { Warn(Error); return; }

			for (int32 Index = 0; Index < Group.Groups.Num() && Index < Objects.Num(); ++Index, ++Number)
			{
				const FMT2EffectScriptGroup& Settings = Group.Groups[Index];
				const FMT2EffectMeshObject& Object = Objects[Index];
				if (Object.VertexCount == 0) { continue; }
				FMT2EffectLook Look;
				Look.bMesh = true;
				TArray<FString> References{Object.Texture};
				if (FPaths::GetExtension(Object.Texture).Equals(TEXT("ifl"), ESearchCase::IgnoreCase))
				{
					References.Reset();
					TArray<FString> Lines;
					FFileHelper::LoadFileToStringArray(Lines, *FMT2EffectImporter::ResolveMeshFile(Context, Record, Object.Texture));
					for (FString& Line : Lines)
					{
						Line.TrimStartAndEndInline();
						if (!Line.IsEmpty()) { References.Add(FPaths::GetPath(Object.Texture.Replace(TEXT("\\"), TEXT("/"))) / Line); }
					}
				}
				for (const FString& Reference : References)
				{
					if (UTexture2D* Frame = Texture(Reference)) { Look.Frames.Add(Frame); }
				}
				FString MeshPath, DataPath;
				FMT2EffectImporter::BuildMeshPaths(Context, Filename, Index, MeshPath, DataPath);
				if (!FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(MeshPath))
					&& !MT2EffectAssets::CreateMesh(MeshPath, DataPath, Object, Error)) { Warn(Error); continue; }
				UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *MeshPath);
				Look.MeshData = LoadObject<UTexture2D>(nullptr, *DataPath);
				if (!Mesh || !Look.MeshData || Look.Frames.IsEmpty())
				{
					Warn(FString::Printf(TEXT("Mesh element %d has no picture (%s)."), Number, *Object.Texture));
					continue;
				}
				Look.MeshRows = MT2EffectAssets::MeshDataRows(Object.VertexCount);
				Look.MeshPositionFrames = Object.PositionFrames();
				Look.MeshCoordinateFrames = Object.CoordinateFrames();
				const bool bBlends = Settings.Int(TEXT("blendingenable")) != 0;
				Look.SourceBlend = bBlends ? Settings.Int(TEXT("blendingsrctype"), 5) : 2;
				Look.DestinationBlend = bBlends ? Settings.Int(TEXT("blendingdesttype"), 6) : 1;
				Look.ColorOperation = Settings.Int(TEXT("coloroperationtype"), 4);
				Look.Billboard = Settings.Int(TEXT("billboardtype"));

				auto* Element = NewObject<UMT2ParticleModuleLegacyEffect>(System, NAME_None, RF_Transactional);
				Element->bMesh = true;
				Element->Billboard = EMT2EffectBillboard::None;
				Element->StartTime = Group.Float(TEXT("starttime"));
				Element->Path = ReadPath(Group);
				Element->MaxParticles = 1;
				Element->MeshFrameOpacity = Object.FrameOpacity;
				Element->MeshFrameDelay = Group.Float(TEXT("meshanimationframedelay"), 0.02f);
				Element->bLoopMesh = Group.Int(TEXT("meshanimationloopenable")) != 0;
				Element->MeshLoopCount = Group.Int(TEXT("meshanimationloopcount"));
				Element->FrameCount = Look.Frames.Num();
				Element->FrameDelay = Settings.Float(TEXT("textureanimationframedelay"));
				Element->bLoopTexture = Settings.Int(TEXT("textureanimationloopenable")) != 0;
				Element->FirstVisibleMeshFrame = Settings.Int(TEXT("textureanimationstartframe"));
				const TArray<FString>* Tint = Settings.Texts(TEXT("colorfactor"));
				if (Tint && Tint->Num() >= 3)
				{
					Element->MeshColor = FLinearColor(FCString::Atof(*(*Tint)[0]), FCString::Atof(*(*Tint)[1]), FCString::Atof(*(*Tint)[2]), 1.0f);
				}
				Element->Alpha = ReadCurve(Settings, TEXT("timeeventalpha"));
				AddEmitter(Element, Material(Look, Number), true, Mesh);
			}
		}
	};

	bool NormalizeCascadeModuleOuters(UParticleSystem* ParticleSystem, FString& OutError)
	{
		if (!ParticleSystem)
		{
			OutError = TEXT("Particle system is null.");
			return false;
		}

		TSet<UParticleModule*> ModulesToMove;
		for (UParticleEmitter* Emitter : ParticleSystem->Emitters)
		{
			if (!Emitter)
			{
				continue;
			}

			TArray<UObject*> EmitterObjects;
			GetObjectsWithOuter(Emitter, EmitterObjects, true);
			for (UObject* Object : EmitterObjects)
			{
				if (UParticleModule* Module = Cast<UParticleModule>(Object))
				{
					ModulesToMove.Add(Module);
				}
			}
		}

		for (UParticleModule* Module : ModulesToMove)
		{
			const FName UniqueName = MakeUniqueObjectName(
				ParticleSystem, Module->GetClass(), Module->GetFName());
			if (!Module->Rename(
				*UniqueName.ToString(), ParticleSystem,
				REN_DontCreateRedirectors | REN_NonTransactional | REN_DoNotDirty))
			{
				OutError = FString::Printf(
					TEXT("Could not move Cascade module %s to particle system %s."),
					*Module->GetPathName(), *ParticleSystem->GetPathName());
				return false;
			}
		}

		for (UParticleEmitter* Emitter : ParticleSystem->Emitters)
		{
			if (!Emitter)
			{
				continue;
			}
			for (UParticleLODLevel* LOD : Emitter->LODLevels)
			{
				if (!LOD)
				{
					continue;
				}
				TArray<UParticleModule*> ReferencedModules = LOD->Modules;
				ReferencedModules.Add(LOD->RequiredModule);
				ReferencedModules.Add(LOD->SpawnModule);
				ReferencedModules.Add(LOD->TypeDataModule);
				for (const UParticleModule* Module : ReferencedModules)
				{
					if (Module && Module->GetOuter() != ParticleSystem)
					{
						OutError = FString::Printf(
							TEXT("Cascade module %s still has invalid outer %s."),
							*Module->GetPathName(), *GetNameSafe(Module->GetOuter()));
						return false;
					}
				}
			}
		}
		return true;
	}
}

FMT2EffectImporter::FMT2EffectImporter()
	: FMT2ImporterBase(EMT2ImportDomain::Effects, TEXT("EffectImporter"))
{
}

bool FMT2EffectImporter::RepairModuleOwnership(UParticleSystem* ParticleSystem, FString& OutError)
{
	OutError.Reset();
	return NormalizeCascadeModuleOuters(ParticleSystem, OutError);
}

bool FMT2EffectImporter::Discover(const FMT2ImportContext& Context, const FMT2AssetScanResult& ScanResult, FMT2ImportDiscovery& OutDiscovery) const
{
	OutDiscovery.Domain = GetDomain();
	FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry"));
	for (const FMT2AssetRecord& Record : ScanResult.GetRecordsByKind(EMT2AssetKind::EffectScript))
	{
		const FString ObjectPath = BuildObjectPath(Context, Record);
		if (Context.bReplaceExisting ||
			!AssetRegistryModule.Get().GetAssetByObjectPath(FSoftObjectPath(ObjectPath)).IsValid())
		{
			OutDiscovery.AssetRecords.Add(Record);
			OutDiscovery.EntryNames.Add(Record.VirtualPath.IsEmpty() ? Record.ContentPath : Record.VirtualPath);
		}
	}
	OutDiscovery.ItemsDiscovered = OutDiscovery.AssetRecords.Num();
	return true;
}

FString FMT2EffectImporter::ResolveMeshFile(const FMT2ImportContext& Context, const FMT2AssetRecord& Record, FString Reference)
{
	Reference.ReplaceInline(TEXT("\\"), TEXT("/"));
	const int32 Global = Reference.Find(TEXT("ymir work/"), ESearchCase::IgnoreCase);
	return Global != INDEX_NONE ? Context.SourceRoot / Reference.Mid(Global) : FPaths::GetPath(Record.AbsolutePath) / Reference;
}

void FMT2EffectImporter::BuildMeshPaths(const FMT2ImportContext& Context, const FString& MeshFile, int32 Object,
	FString& OutMesh, FString& OutData)
{
	FMT2AssetRecord Source;
	Source.AbsolutePath = MeshFile;
	Source.RelativePath = MeshFile;
	// Relative to the folder above, as the scanner does it: the first part is the name of the pack.
	FString Root = Context.SourceRoot;
	FPaths::NormalizeDirectoryName(Root);
	FPaths::MakePathRelativeTo(Source.RelativePath, *Root);
	Source.VirtualPath = FMT2AssetScanner::NormalizeVirtualPath(Source.RelativePath, Source.PackName, Source.ContentPath);
	const FString Folder = BuildDestinationPath(Context, Source);
	const FString Stem = FMT2AssetScanner::SanitizePackagePathSegment(FPaths::GetBaseFilename(MeshFile));
	OutMesh = ObjectPathIn(Folder, FString::Printf(TEXT("SM_FX_%s_%02d"), *Stem, Object));
	OutData = ObjectPathIn(Folder, FString::Printf(TEXT("T_FX_%s_%02d_Data"), *Stem, Object));
}

bool FMT2EffectImporter::PrepareShared(const FMT2ImportContext& Context, FMT2ImportResult& OutResult)
{
	MT2EffectAssets::BuildMasterMaterials();
	if (!Context.ScanResult) { return false; }
	TSet<FString> Done;
	for (const FMT2AssetRecord& Record : Context.ScanResult->GetRecordsByKind(EMT2AssetKind::EffectScript))
	{
		FMT2EffectScriptGroup Root;
		if (!MT2EffectSource::ReadScript(Record.AbsolutePath, Root)) { continue; }
		FEffectBuild Build{Context, Record, OutResult};
		for (const FMT2EffectScriptGroup& Group : Root.Groups)
		{
			if (const FMT2EffectScriptGroup* Drawing = Group.Find(TEXT("particleproperty")))
			{
				if (const TArray<FString>* References = Drawing->Texts(TEXT("texturefiles")))
				{
					for (const FString& Reference : *References)
					{
						const FMT2AssetRecord* Source = FMT2TextureImporter::FindRecordForReference(*Context.ScanResult, Reference, Record);
						if (Source && !Done.Contains(Source->AbsolutePath)) { Done.Add(Source->AbsolutePath); Build.Texture(Reference); }
					}
				}
			}
			if (Group.Name != TEXT("mesh")) { continue; }
			const FString Filename = ResolveMeshFile(Context, Record, Group.Text(TEXT("meshfilename")));
			if (Done.Contains(Filename.ToLower())) { continue; }
			Done.Add(Filename.ToLower());
			TArray<FMT2EffectMeshObject> Objects;
			FString Error;
			if (!MT2EffectSource::ReadMesh(Filename, Objects, Error)) { OutResult.AddWarning(Error, Record.AbsolutePath); continue; }
			for (int32 Index = 0; Index < Objects.Num(); ++Index)
			{
				Build.Texture(Objects[Index].Texture);
				FString MeshPath, DataPath;
				BuildMeshPaths(Context, Filename, Index, MeshPath, DataPath);
				if (Objects[Index].VertexCount > 0 && !MT2EffectAssets::CreateMesh(MeshPath, DataPath, Objects[Index], Error))
				{
					OutResult.AddWarning(Error, Record.AbsolutePath);
				}
				else { ++OutResult.ItemsImported; }
			}
		}
	}
	OutResult.bSucceeded = !OutResult.HasErrors();
	return OutResult.bSucceeded;
}

bool FMT2EffectImporter::Import(const FMT2ImportRequest& Request, FMT2ImportResult& OutResult)
{
	if (!CanImport(Request, OutResult)) { return false; }
	if (Request.Selection.AssetRecords.IsEmpty())
	{
		OutResult.AddWarning(TEXT("No effect records were selected."));
		OutResult.bSucceeded = true;
		return true;
	}
	const int32 MaxItems = Request.MaxItems > 0 ? FMath::Min(Request.MaxItems, Request.Selection.AssetRecords.Num())
		: Request.Selection.AssetRecords.Num();
	FScopedSlowTask Progress(static_cast<float>(MaxItems), NSLOCTEXT("FMT2EffectImporter", "ImportEffectsProgress", "Importing effects..."));
	Progress.MakeDialog(true);
	for (int32 RecordIndex = 0; RecordIndex < MaxItems; ++RecordIndex)
	{
		const FMT2AssetRecord& Record = Request.Selection.AssetRecords[RecordIndex];
		Progress.EnterProgressFrame(1.0f, FText::Format(
			NSLOCTEXT("FMT2EffectImporter", "ImportEffectProgressFormat", "Importing effect {0} of {1}: {2}"),
			FText::AsNumber(RecordIndex + 1), FText::AsNumber(MaxItems), FText::FromString(Record.ContentPath)));
		if (Request.Context.IsStopRequested() || Progress.ShouldCancel())
		{
			OutResult.AddWarning(TEXT("Effect import stopped by user."));
			break;
		}
		++OutResult.ItemsDiscovered;
		const FString ObjectPath = BuildObjectPath(Request.Context, Record);
		if (Record.Kind != EMT2AssetKind::EffectScript || (!Request.Context.bReplaceExisting &&
			FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(ObjectPath))))
		{
			++OutResult.ItemsSkipped;
			continue;
		}
		FMT2EffectScriptGroup Root;
		if (!MT2EffectSource::ReadScript(Record.AbsolutePath, Root) || Root.Groups.IsEmpty())
		{
			++OutResult.ItemsSkipped;
			OutResult.AddError(TEXT("Effect script contains no readable elements."), Record.AbsolutePath);
			continue;
		}
		OutResult.CreatedPackages.Add(ObjectPath);
		if (Request.Context.bDryRun)
		{
			++OutResult.ItemsSkipped;
			continue;
		}

		// A new object every time: an old one would keep modules the new effect does not have.
		FString Error;
		if (!MT2EffectAssets::MakeRoom(ObjectPath, Error))
		{
			++OutResult.ItemsSkipped;
			OutResult.AddError(Error, Record.AbsolutePath);
			continue;
		}
		FEffectBuild Build{Request.Context, Record, OutResult};
		Build.System = NewObject<UParticleSystem>(CreatePackage(*FPackageName::ObjectPathToPackageName(ObjectPath)),
			*MakeParticleAssetName(Record), RF_Public | RF_Standalone | RF_Transactional);
		Build.Folder = BuildDestinationPath(Request.Context, Record);
		Build.Stem = MakeParticleAssetName(Record);
		Build.Stem.RemoveFromStart(TEXT("PS_"), ESearchCase::IgnoreCase);
		// The original draws all particles first and the meshes over them.
		int32 Number = 0;
		for (const FMT2EffectScriptGroup& Group : Root.Groups)
		{
			if (Group.Name == TEXT("particle")) { Build.AddParticles(Group, Number++); }
		}
		for (const FMT2EffectScriptGroup& Group : Root.Groups)
		{
			if (Group.Name == TEXT("mesh")) { Build.AddMeshes(Group, Number); }
			else if (Group.Name == TEXT("light")) { Build.Warn(TEXT("Lights of effects are not imported.")); }
		}
		if (Build.System->Emitters.IsEmpty()) { Build.Warn(TEXT("Nothing of this effect can be seen.")); }
		if (!NormalizeCascadeModuleOuters(Build.System, Error))
		{
			++OutResult.ItemsSkipped;
			OutResult.AddError(Error, Record.AbsolutePath);
			continue;
		}
		Build.System->MarkPackageDirty();
		FAssetRegistryModule::AssetCreated(Build.System);
		++OutResult.ItemsImported;
	}
	if (OutResult.ItemsImported > 0)
	{
		OutResult.AddInfo(FString::Printf(TEXT("Imported %d effects with the rules of the original client."), OutResult.ItemsImported));
	}
	OutResult.bSucceeded = !OutResult.HasErrors();
	return OutResult.bSucceeded;
}

FString FMT2EffectImporter::BuildDestinationPath(const FMT2ImportContext& Context, const FMT2AssetRecord& Record)
{
	return FMT2AssetScanner::BuildContentPackagePath(Context.DestinationRoot, Record);
}

FString FMT2EffectImporter::BuildObjectPath(const FMT2ImportContext& Context, const FMT2AssetRecord& Record)
{
	const FString AssetName = MakeParticleAssetName(Record);
	const FString PackagePath = BuildDestinationPath(Context, Record) / AssetName;
	return PackagePath + TEXT(".") + AssetName;
}
