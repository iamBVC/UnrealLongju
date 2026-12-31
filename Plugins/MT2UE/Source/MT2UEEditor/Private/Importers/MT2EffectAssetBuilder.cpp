/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "Importers/MT2EffectAssetBuilder.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/Texture2DArray.h"
#include "HAL/FileManager.h"
#include "ImageCore.h"
#include "Importers/MT2EffectSourceReader.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionComponentMask.h"
#include "Materials/MaterialExpressionCustom.h"
#include "Materials/MaterialExpressionDynamicParameter.h"
#include "Materials/MaterialExpressionEyeAdaptationInverse.h"
#include "Materials/MaterialExpressionParticleColor.h"
#include "Materials/MaterialExpressionParticlePositionWS.h"
#include "Materials/MaterialExpressionParticleSize.h"
#include "Materials/MaterialExpressionPreSkinnedPosition.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "Materials/MaterialExpressionTextureObjectParameter.h"
#include "Materials/MaterialExpressionTransform.h"
#include "Materials/MaterialExpressionWorldPosition.h"
#include "Materials/MaterialExpressionAdd.h"
#include "Materials/MaterialExpressionSubtract.h"
#include "Materials/MaterialInstanceConstant.h"
#include "MeshDescription.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "StaticMeshAttributes.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

namespace
{
	const TCHAR* MasterFolder = TEXT("/Game/Materials/Effects");
	constexpr int32 MeshDataWidth = 1024;

	FString MasterPath(bool bMesh, bool bManyFrames)
	{
		const FString Name = FString::Printf(TEXT("M_MT2Effect_%s%s"), bMesh ? TEXT("Mesh") : TEXT("Sprite"), bManyFrames ? TEXT("Frames") : TEXT(""));
		return FString(MasterFolder) / Name + TEXT(".") + Name;
	}

	/** Where the corner of a sprite stands relative to its middle, for every way the original turns them. */
	const TCHAR* SpriteCornerCode = TEXT(R"HLSL(
float3 Forward = ResolvedView.ViewForward;
float3 Right = ResolvedView.ViewRight;
float3 Up = ResolvedView.ViewUp;
float Face = floor(Frame / 1024.0f);
float S, C;
sincos(Rotation, S, C);
float3 U;
float3 W;
if (Stretch > 0.5f)
{
	float3 Way = float3(DirectionX, DirectionY, 1.0f - abs(DirectionX) - abs(DirectionY));
	if (Way.z < 0.0f) { Way.xy = (1.0f - abs(Way.yx)) * float2(Way.x >= 0.0f ? 1.0f : -1.0f, Way.y >= 0.0f ? 1.0f : -1.0f); }
	U = normalize(Way);
	W = cross(Forward, U);
	W /= max(length(W), 0.0001f);
}
else if (Billboard > 2.5f && Billboard < 3.5f)
{
	U = float3(-C, -S, 0.0f);
	W = float3(-S, C, 0.0f);
}
else
{
	if (Billboard > 1.5f)
	{
		Right = normalize(float3(Right.xy, 0.0f) + float3(0.0f, 0.00001f, 0.0f));
		Up = float3(0.0f, 0.0f, 1.0f);
	}
	U = Right * C - Up * S;
	W = Up * C + Right * S;
}
float Turn = 0.0f;
if (Billboard > 4.5f) { Turn = Face < 0.5f ? 0.0f : (Face < 1.5f ? 1.0471976f : -1.0471976f); }
else if (Billboard > 3.5f) { Turn = Face < 0.5f ? 0.5235988f : -0.5235988f; }
sincos(Turn, S, C);
U.xy = float2(U.x * C - U.y * S, U.y * C + U.x * S);
W.xy = float2(W.x * C - W.y * S, W.y * C + W.x * S);
return U * (Coordinate.x - 0.5f) * Size.x + W * (0.5f - Coordinate.y) * Size.y;
)HLSL");

	/** Where a vertex of an animated mesh stands, relative to the static mesh. */
	const TCHAR* MeshVertexCode = TEXT(R"HLSL(
int Vertex = (int)round(Index.x);
int Shown = min((int)round(Frame), (int)PositionFrames - 1);
float3 P = Data.Load(int3(Vertex % 1024, Vertex / 1024 + Shown * (int)Rows, 0)).xyz;
if (Billboard > 0.5f)
{
	float3 V = float3(-P.x, P.y, P.z);
	if (Billboard < 1.5f)
	{
		float S, C;
		sincos(90.0f, S, C);
		V = float3(V.x, V.y * C - V.z * S, V.y * S + V.z * C);
		P = V.x * ResolvedView.ViewRight + V.y * ResolvedView.ViewUp - V.z * ResolvedView.ViewForward;
	}
	else if (Billboard < 2.5f)
	{
		P = V.x * float3(ResolvedView.ViewRight.xy, 0.0f) + V.y * float3(ResolvedView.ViewUp.xy, 0.0f) + float3(0.0f, 0.0f, V.z);
	}
	else
	{
		float3 To = float3(DirectionX, DirectionY, 1.0f - abs(DirectionX) - abs(DirectionY));
		if (To.z < 0.0f) { To.xy = (1.0f - abs(To.yx)) * float2(To.x >= 0.0f ? 1.0f : -1.0f, To.y >= 0.0f ? 1.0f : -1.0f); }
		To = normalize(To);
		float3 From = float3(0.0f, -1.0f, 0.0f);
		float4 Q = float4(cross(From, To), 1.0f + dot(From, To));
		Q = dot(Q, Q) < 0.0001f ? float4(0.0f, 0.0f, 1.0f, 0.0f) : normalize(Q);
		P = P + 2.0f * cross(Q.xyz, cross(Q.xyz, P) + Q.w * P);
	}
}
return P - Rest;
)HLSL");

	const TCHAR* MeshCoordinateCode = TEXT(R"HLSL(
int Vertex = (int)round(Index.x);
int Shown = min((int)round(Frame), (int)CoordinateFrames - 1);
return Data.Load(int3(Vertex % 1024, Vertex / 1024 + ((int)PositionFrames + Shown) * (int)Rows, 0)).xy;
)HLSL");

	/**
	 * The original mixes gamma values straight into an 8 bit picture. Unreal mixes light and bends it afterwards, so
	 * the element is weighed against a picture of average brightness and turned into the light that gives the same
	 * result on screen.
	 */
	const TCHAR* BlendCode = TEXT(R"HLSL(
float3 Picture = pow(max(Texel.rgb, 0.0f), 1.0f / 2.2f);
float3 Tint = Factor.rgb;
float A = saturate(Texel.a * Factor.a);
float3 Color = Picture * Tint;
if (Operation < 2.5f) { Color = Tint; }
else if (Operation < 3.5f) { Color = Picture; }
else if (Operation < 4.5f) { Color = Picture * Tint; }
else if (Operation < 5.5f) { Color = Picture * Tint * 2.0f; }
else if (Operation < 6.5f) { Color = Picture * Tint * 4.0f; }
else if (Operation < 7.5f) { Color = Picture + Tint; }
else { Color = Picture + Tint - 0.5f; }
Color = saturate(Color);
// What only adds light mostly lies in several layers, each on top of the light of the others.
float3 Behind = Source < 11.5f && (abs(Destination - 2.0f) < 0.5f || abs(Destination - 7.0f) < 0.5f) ? lerp(Background, GlowBackground, saturate(3.0f * A * max(Color.r, max(Color.g, Color.b)))) : Background;
float3 SourceWeight = A;
if (Source < 1.5f) { SourceWeight = 0.0f; }
else if (Source < 2.5f) { SourceWeight = 1.0f; }
else if (Source < 3.5f) { SourceWeight = Color; }
else if (Source < 4.5f) { SourceWeight = 1.0f - Color; }
else if (Source < 5.5f) { SourceWeight = A; }
else if (Source < 6.5f) { SourceWeight = 1.0f - A; }
else if (Source < 7.5f) { SourceWeight = 1.0f; }
else if (Source < 8.5f) { SourceWeight = 0.0f; }
else if (Source < 9.5f) { SourceWeight = Behind; }
else if (Source < 10.5f) { SourceWeight = 1.0f - Behind; }
float3 Kept = 1.0f;
float Rule = Source > 11.5f ? 6.0f : Destination;
if (Rule < 1.5f) { Kept = 0.0f; }
else if (Rule < 2.5f) { Kept = 1.0f; }
else if (Rule < 3.5f) { Kept = Color; }
else if (Rule < 4.5f) { Kept = 1.0f - Color; }
else if (Rule < 5.5f) { Kept = A; }
else if (Rule < 6.5f) { Kept = 1.0f - A; }
else if (Rule < 7.5f) { Kept = 1.0f; }
else if (Rule < 8.5f) { Kept = 0.0f; }
else if (Rule < 9.5f) { Kept = Behind; }
else { Kept = 1.0f - Behind; }
float KeptShare = dot(Kept, float3(0.299f, 0.587f, 0.114f));
float3 Wanted = saturate(Color * SourceWeight + Behind * Kept);
// The way back through Unreal's film curve: into its color space, along the curve, and out again.
float3 Shown[2] = {pow(Wanted, 2.2f), pow(Behind, 2.2f)};
float3 Lights[2];
for (int Index = 0; Index < 2; ++Index)
{
	float3 V = float3(dot(Shown[Index], float3(0.619723f, 0.306487f, 0.073786f)), dot(Shown[Index], float3(0.054197f, 0.841605f, 0.104201f)),
		dot(Shown[Index], float3(0.006692f, 0.068559f, 0.924749f)));
	V = clamp(V, 0.0005f, WhiteLevel);
	float3 X = log(V / (1.04f - V));
	V = exp(((((( -0.000008f * X - 0.000190f) * X - 0.001094f) * X + 0.004237f) * X + 0.058475f) * X + 0.758295f) * X - 0.667337f);
	Lights[Index] = max(float3(dot(V, float3(1.832641f, -0.748974f, -0.083667f)), dot(V, float3(-0.152213f, 1.294528f, -0.142315f)),
		dot(V, float3(-0.037302f, -0.177610f, 1.214912f))), 0.0f);
}
float3 Light = Lights[0];
float3 Already = Lights[1];
return float4(max(Light - Already * KeptShare, 0.0f) * Brightness, 1.0f - KeptShare);
)HLSL");

	bool SaveGenerated(UObject* Asset)
	{
		UPackage* Package = Asset->GetOutermost();
		FAssetRegistryModule::AssetCreated(Asset);
		Package->MarkPackageDirty();
		Package->MarkAsFullyLoaded();
		FSavePackageArgs Args;
		Args.TopLevelFlags = RF_Public | RF_Standalone;
		return UPackage::SavePackage(Package, Asset,
			*FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetAssetPackageExtension()), Args);
	}

	struct FMaterialWriter
	{
		UMaterial* Material;
		int32 Count = 0;

		template <typename T>
		T* Add()
		{
			T* Node = NewObject<T>(Material);
			Node->Material = Material;
			Node->MaterialExpressionEditorX = -900 + (Count % 3) * 260;
			Node->MaterialExpressionEditorY = (Count / 3) * 170;
			++Count;
			Material->GetEditorOnlyData()->ExpressionCollection.AddExpression(Node);
			return Node;
		}

		UMaterialExpressionScalarParameter* Number(const TCHAR* Name, float Value)
		{
			auto* Node = Add<UMaterialExpressionScalarParameter>();
			Node->ParameterName = Name;
			Node->DefaultValue = Value;
			return Node;
		}

		struct FPin { const TCHAR* Name; UMaterialExpression* Node; int32 Output = 0; };

		UMaterialExpressionCustom* Code(const TCHAR* Description, const TCHAR* Text, ECustomMaterialOutputType Type, const TArray<FPin>& Pins)
		{
			auto* Node = Add<UMaterialExpressionCustom>();
			Node->Description = Description;
			Node->Code = Text;
			Node->OutputType = Type;
			Node->Inputs.Reset();
			for (const FPin& Pin : Pins)
			{
				FCustomInput& Input = Node->Inputs.AddDefaulted_GetRef();
				Input.InputName = Pin.Name;
				Input.Input.Connect(Pin.Output, Pin.Node);
			}
			return Node;
		}
	};

	UMaterial* BuildMaster(bool bMesh, bool bManyFrames)
	{
		const FString ObjectPath = MasterPath(bMesh, bManyFrames);
		const FString PackageName = FPackageName::ObjectPathToPackageName(ObjectPath);
		UMaterial* Material = FPackageName::DoesPackageExist(PackageName) ? LoadObject<UMaterial>(nullptr, *ObjectPath) : nullptr;
		if (!Material)
		{
			Material = NewObject<UMaterial>(CreatePackage(*PackageName), *FPackageName::ObjectPathToObjectName(ObjectPath),
				RF_Public | RF_Standalone | RF_Transactional);
		}
		Material->PreEditChange(nullptr);
		UMaterialEditorOnlyData* Data = Material->GetEditorOnlyData();
		Data->ExpressionCollection.Empty();
		Material->BlendMode = BLEND_AlphaComposite;
		Material->SetShadingModel(MSM_Unlit);
		Material->TwoSided = true;
		Material->bUsedWithParticleSprites = !bMesh;
		Material->bUsedWithMeshParticles = bMesh;
		Material->bUseTranslucencyVertexFog = false;

		FMaterialWriter Writer{Material};
		using FPin = FMaterialWriter::FPin;
		auto* Values = Writer.Add<UMaterialExpressionDynamicParameter>();
		Values->ParamNames = {TEXT("RotationOrMeshFrame"), TEXT("TextureFrame"), TEXT("DirectionX"), TEXT("DirectionY")};
		auto* Coordinate = Writer.Add<UMaterialExpressionTextureCoordinate>();
		auto* Billboard = Writer.Number(TEXT("Billboard"), 0.0f);
		if (bMesh)
		{
			auto* MeshData = Writer.Add<UMaterialExpressionTextureObjectParameter>();
			MeshData->ParameterName = TEXT("MeshData");
			MeshData->SamplerType = SAMPLERTYPE_LinearColor;
			MeshData->Texture = LoadObject<UTexture>(nullptr, *(FString(MasterFolder) / TEXT("T_MT2Effect_NoMesh.T_MT2Effect_NoMesh")));
			auto* Index = Writer.Add<UMaterialExpressionTextureCoordinate>();
			Index->CoordinateIndex = 1;
			auto* Rows = Writer.Number(TEXT("MeshRows"), 1.0f);
			auto* PositionFrames = Writer.Number(TEXT("MeshPositionFrames"), 1.0f);
			auto* CoordinateFrames = Writer.Number(TEXT("MeshCoordinateFrames"), 1.0f);
			auto* Rest = Writer.Add<UMaterialExpressionPreSkinnedPosition>();
			auto* Vertex = Writer.Code(TEXT("Original mesh animation"), MeshVertexCode, CMOT_Float3, {
				FPin{TEXT("Data"), MeshData}, {TEXT("Index"), Index}, {TEXT("Frame"), Values, 0}, {TEXT("DirectionX"), Values, 2},
				{TEXT("DirectionY"), Values, 3}, {TEXT("Rows"), Rows}, {TEXT("PositionFrames"), PositionFrames},
				{TEXT("Billboard"), Billboard}, {TEXT("Rest"), Rest}});
			auto* ToWorld = Writer.Add<UMaterialExpressionTransform>();
			ToWorld->TransformSourceType = TRANSFORMSOURCE_Instance;
			ToWorld->TransformType = TRANSFORM_World;
			ToWorld->Input.Connect(0, Vertex);
			Data->WorldPositionOffset.Connect(0, ToWorld);
			auto* MovedCoordinate = Writer.Code(TEXT("Original mesh coordinates"), MeshCoordinateCode, CMOT_Float2, {
				FPin{TEXT("Data"), MeshData}, {TEXT("Index"), Index}, {TEXT("Frame"), Values, 0}, {TEXT("Rows"), Rows},
				{TEXT("PositionFrames"), PositionFrames}, {TEXT("CoordinateFrames"), CoordinateFrames}});
			Material->NumCustomizedUVs = 1;
			Data->CustomizedUVs[0].Connect(0, MovedCoordinate);
		}
		else
		{
			auto* Size = Writer.Add<UMaterialExpressionParticleSize>();
			auto* Stretch = Writer.Number(TEXT("Stretch"), 0.0f);
			auto* Corner = Writer.Code(TEXT("Original sprite corners"), SpriteCornerCode, CMOT_Float3, {
				FPin{TEXT("Coordinate"), Coordinate}, {TEXT("Size"), Size}, {TEXT("Rotation"), Values, 0}, {TEXT("Frame"), Values, 1},
				{TEXT("DirectionX"), Values, 2}, {TEXT("DirectionY"), Values, 3}, {TEXT("Billboard"), Billboard}, {TEXT("Stretch"), Stretch}});
			auto* ToMiddle = Writer.Add<UMaterialExpressionSubtract>();
			ToMiddle->A.Connect(0, Writer.Add<UMaterialExpressionParticlePositionWS>());
			auto* Here = Writer.Add<UMaterialExpressionWorldPosition>();
			Here->WorldPositionShaderOffset = WPT_ExcludeAllShaderOffsets;
			ToMiddle->B.Connect(0, Here);
			auto* Offset = Writer.Add<UMaterialExpressionAdd>();
			Offset->A.Connect(0, ToMiddle);
			Offset->B.Connect(0, Corner);
			Data->WorldPositionOffset.Connect(0, Offset);
		}

		auto* Picture = Writer.Add<UMaterialExpressionTextureObjectParameter>();
		Picture->ParameterName = TEXT("Diffuse");
		Picture->SamplerType = SAMPLERTYPE_Color;
		Picture->Texture = bManyFrames ? LoadObject<UTexture>(nullptr, *(FString(MasterFolder) / TEXT("T_MT2Effect_NoFrames.T_MT2Effect_NoFrames")))
			: LoadObject<UTexture>(nullptr, TEXT("/Engine/EngineResources/DefaultTexture.DefaultTexture"));
		auto* Texel = Writer.Code(TEXT("Picture of the frame"), bManyFrames
			? TEXT("return ProcessMaterialColorTextureLookup(Diffuse.Sample(DiffuseSampler, float3(Coordinate, round(fmod(Frame, 1024.0f)))));")
			: TEXT("return ProcessMaterialColorTextureLookup(Diffuse.Sample(DiffuseSampler, Coordinate));"), CMOT_Float4,
			{FPin{TEXT("Diffuse"), Picture}, {TEXT("Coordinate"), Coordinate}, {TEXT("Frame"), Values, 1}});
		auto* Factor = Writer.Add<UMaterialExpressionParticleColor>();
		auto* Blend = Writer.Code(TEXT("Original blending"), BlendCode, CMOT_Float4, {
			FPin{TEXT("Texel"), Texel}, {TEXT("Factor"), Factor, 5}, {TEXT("Operation"), Writer.Number(TEXT("ColorOperation"), 4.0f)},
			{TEXT("Source"), Writer.Number(TEXT("SourceBlend"), 5.0f)}, {TEXT("Destination"), Writer.Number(TEXT("DestinationBlend"), 2.0f)},
			{TEXT("Background"), Writer.Number(TEXT("Background"), 0.3f)}, {TEXT("GlowBackground"), Writer.Number(TEXT("GlowBackground"), 0.6f)}, {TEXT("WhiteLevel"), Writer.Number(TEXT("WhiteLevel"), 0.93f)},
			{TEXT("Brightness"), Writer.Number(TEXT("Brightness"), 1.0f)}});
		auto* Color = Writer.Add<UMaterialExpressionComponentMask>();
		Color->Input.Connect(0, Blend);
		Color->R = Color->G = Color->B = 1;
		auto* Opacity = Writer.Add<UMaterialExpressionComponentMask>();
		Opacity->Input.Connect(0, Blend);
		Opacity->A = 1;
		// The effects keep their brightness on screen whatever exposure a map uses.
		auto* AnyExposure = Writer.Add<UMaterialExpressionEyeAdaptationInverse>();
		AnyExposure->LightValueInput.Connect(0, Color);
		Data->EmissiveColor.Connect(0, AnyExposure);
		Data->Opacity.Connect(0, Opacity);
		Material->PostEditChange();
		SaveGenerated(Material);
		return Material;
	}

	void SaveHalfTexture(const FString& ObjectPath, int32 Width, int32 Height, const TArray64<FFloat16Color>& Pixels)
	{
		auto* Texture = NewObject<UTexture2D>(CreatePackage(*FPackageName::ObjectPathToPackageName(ObjectPath)),
			*FPackageName::ObjectPathToObjectName(ObjectPath), RF_Public | RF_Standalone | RF_Transactional);
		Texture->PreEditChange(nullptr);
		Texture->Source.Init(Width, Height, 1, 1, TSF_RGBA16F, reinterpret_cast<const uint8*>(Pixels.GetData()));
		Texture->SRGB = false;
		Texture->CompressionSettings = TC_HDR;
		Texture->MipGenSettings = TMGS_NoMipmaps;
		Texture->PowerOfTwoMode = ETexturePowerOfTwoSetting::None;
		Texture->Filter = TF_Nearest;
		Texture->NeverStream = true;
		Texture->LODGroup = TEXTUREGROUP_16BitData;
		Texture->PostEditChange();
		SaveGenerated(Texture);
	}

	/** All frames as slices of one texture, so that every one keeps its own edges. */
	UTexture* CreateFrames(const FString& ObjectPath, const TArray<UTexture2D*>& Frames, FString& OutError)
	{
		if (!MT2EffectAssets::MakeRoom(ObjectPath, OutError)) { return nullptr; }
		TArray<FImage> Images;
		int32 Width = 0;
		int32 Height = 0;
		for (UTexture2D* Frame : Frames)
		{
			FImage& Image = Images.AddDefaulted_GetRef();
			if (!Frame || !Frame->Source.GetMipImage(Image, 0))
			{
				OutError = FString::Printf(TEXT("A frame of %s has no picture."), *ObjectPath);
				return nullptr;
			}
			Width = FMath::Max(Width, Image.SizeX);
			Height = FMath::Max(Height, Image.SizeY);
		}
		TArray64<uint8> Pixels;
		for (FImage& Image : Images)
		{
			FImage Fitted;
			if (Image.SizeX == Width && Image.SizeY == Height) { Image.CopyTo(Fitted, ERawImageFormat::BGRA8, EGammaSpace::sRGB); }
			else { FImageCore::ResizeImageAllocDest(Image, Fitted, Width, Height, ERawImageFormat::BGRA8, EGammaSpace::sRGB); }
			Pixels.Append(Fitted.RawData);
		}
		UTexture2DArray* Array = NewObject<UTexture2DArray>(CreatePackage(*FPackageName::ObjectPathToPackageName(ObjectPath)),
			*FPackageName::ObjectPathToObjectName(ObjectPath), RF_Public | RF_Standalone | RF_Transactional);
		Array->PreEditChange(nullptr);
		Array->bSourceGeneratedFromSourceTexturesArray = false;
		Array->Source.Init(Width, Height, Images.Num(), 1, TSF_BGRA8, Pixels.GetData());
		Array->SRGB = true;
		Array->AddressX = Array->AddressY = TA_Wrap;
		Array->CompressionSettings = Frames[0]->CompressionSettings;
		Array->LODGroup = Frames[0]->LODGroup;
		Array->PostEditChange();
		SaveGenerated(Array);
		return Array;
	}
}

bool MT2EffectAssets::MakeRoom(const FString& ObjectPath, FString& OutError)
{
	const FString PackageName = FPackageName::ObjectPathToPackageName(ObjectPath);
	if (UObject* Existing = FindObject<UObject>(nullptr, *ObjectPath))
	{
		Existing->ClearFlags(RF_Public | RF_Standalone);
		Existing->Rename(*MakeUniqueObjectName(GetTransientPackage(), Existing->GetClass()).ToString(), GetTransientPackage(),
			REN_DontCreateRedirectors | REN_NonTransactional | REN_DoNotDirty);
	}
	if (UPackage* Package = FindPackage(nullptr, *PackageName))
	{
		// Nothing of the old file is needed any more, and a half loaded package could not be saved.
		ResetLoaders(Package);
		Package->MarkAsFullyLoaded();
	}
	const FString Filename = FPackageName::LongPackageNameToFilename(PackageName, FPackageName::GetAssetPackageExtension());
	for (const TCHAR* Extension : {TEXT("uasset"), TEXT("uexp"), TEXT("ubulk")})
	{
		const FString Part = FPaths::ChangeExtension(Filename, Extension);
		if (IFileManager::Get().FileExists(*Part) && !IFileManager::Get().Delete(*Part, false, true, true))
		{
			OutError = FString::Printf(TEXT("Could not replace %s"), *Part);
			return false;
		}
	}
	return true;
}

void MT2EffectAssets::BuildMasterMaterials()
{
	const FString Path = FString(MasterFolder) / TEXT("T_MT2Effect_NoFrames.T_MT2Effect_NoFrames");
	FString Error;
	if (!FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(Path)))
	{
		UTexture2D* Placeholder = LoadObject<UTexture2D>(nullptr, TEXT("/Engine/EngineResources/DefaultTexture.DefaultTexture"));
		CreateFrames(Path, {Placeholder, Placeholder}, Error);
	}
	const FString MeshPath = FString(MasterFolder) / TEXT("T_MT2Effect_NoMesh.T_MT2Effect_NoMesh");
	if (!FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(MeshPath)))
	{
		TArray64<FFloat16Color> Pixels;
		Pixels.SetNumZeroed(2);
		SaveHalfTexture(MeshPath, 1, 2, Pixels);
	}
	for (const bool bMesh : {false, true})
	{
		for (const bool bManyFrames : {false, true}) { BuildMaster(bMesh, bManyFrames); }
	}
}

UMaterialInterface* MT2EffectAssets::LoadMasterMaterial(bool bMesh, bool bManyFrames)
{
	const FString Path = MasterPath(bMesh, bManyFrames);
	if (!FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(Path))) { BuildMasterMaterials(); }
	return LoadObject<UMaterialInterface>(nullptr, *Path);
}

UMaterialInstanceConstant* MT2EffectAssets::CreateMaterial(const FString& ObjectPath, const FString& FramesObjectPath,
	const FMT2EffectLook& Look, FString& OutError)
{
	const bool bManyFrames = Look.Frames.Num() > 1;
	UMaterialInterface* Master = LoadMasterMaterial(Look.bMesh, bManyFrames);
	UTexture* Picture = Look.Frames.IsEmpty() ? nullptr : bManyFrames ? CreateFrames(FramesObjectPath, Look.Frames, OutError) : Look.Frames[0];
	if (!Master || !Picture || !MakeRoom(ObjectPath, OutError))
	{
		if (OutError.IsEmpty()) { OutError = FString::Printf(TEXT("%s has no picture or no shared material."), *ObjectPath); }
		return nullptr;
	}
	auto* Material = NewObject<UMaterialInstanceConstant>(CreatePackage(*FPackageName::ObjectPathToPackageName(ObjectPath)),
		*FPackageName::ObjectPathToObjectName(ObjectPath), RF_Public | RF_Standalone | RF_Transactional);
	Material->PreEditChange(nullptr);
	Material->SetParentEditorOnly(Master);
	Material->SetTextureParameterValueEditorOnly(FMaterialParameterInfo(TEXT("Diffuse")), Picture);
	auto Number = [Material](const TCHAR* Name, float Value, float Default)
	{
		if (Value != Default) { Material->SetScalarParameterValueEditorOnly(FMaterialParameterInfo(Name), Value); }
	};
	Number(TEXT("SourceBlend"), Look.SourceBlend, 5.0f);
	Number(TEXT("DestinationBlend"), Look.DestinationBlend, 2.0f);
	Number(TEXT("ColorOperation"), Look.ColorOperation, 4.0f);
	Number(TEXT("Billboard"), Look.Billboard, 0.0f);
	if (Look.bMesh)
	{
		Material->SetTextureParameterValueEditorOnly(FMaterialParameterInfo(TEXT("MeshData")), Look.MeshData);
		Number(TEXT("MeshRows"), Look.MeshRows, 1.0f);
		Number(TEXT("MeshPositionFrames"), Look.MeshPositionFrames, 1.0f);
		Number(TEXT("MeshCoordinateFrames"), Look.MeshCoordinateFrames, 1.0f);
	}
	else { Number(TEXT("Stretch"), Look.bStretch ? 1.0f : 0.0f, 0.0f); }
	Material->PostEditChange();
	SaveGenerated(Material);
	return Material;
}

int32 MT2EffectAssets::MeshDataRows(int32 VertexCount)
{
	return FMath::Max(1, FMath::DivideAndRoundUp(VertexCount, MeshDataWidth));
}

bool MT2EffectAssets::CreateMesh(const FString& MeshObjectPath, const FString& DataObjectPath, const FMT2EffectMeshObject& Object, FString& OutError)
{
	if (Object.VertexCount <= 0)
	{
		OutError = FString::Printf(TEXT("%s has no triangles."), *MeshObjectPath);
		return false;
	}
	if (!MakeRoom(DataObjectPath, OutError) || !MakeRoom(MeshObjectPath, OutError)) { return false; }

	const int32 Rows = MeshDataRows(Object.VertexCount);
	const int32 PositionFrames = Object.PositionFrames();
	const int32 Height = Rows * (PositionFrames + Object.CoordinateFrames());
	const int32 Width = Rows > 1 ? MeshDataWidth : Object.VertexCount;
	TArray64<FFloat16Color> Pixels;
	Pixels.SetNumZeroed(static_cast<int64>(Width) * Height);
	auto PixelAt = [&](int32 Frame, int32 Vertex) -> FFloat16Color&
	{
		return Pixels[static_cast<int64>(Frame * Rows + Vertex / MeshDataWidth) * Width + Vertex % MeshDataWidth];
	};
	FBox3f Bounds(ForceInit);
	for (int32 Index = 0; Index < Object.Positions.Num(); ++Index)
	{
		const FVector3f Place(-Object.Positions[Index].X, Object.Positions[Index].Y, Object.Positions[Index].Z);
		Bounds += Place;
		PixelAt(Index / Object.VertexCount, Index % Object.VertexCount) = FFloat16Color(FLinearColor(Place.X, Place.Y, Place.Z, 1.0f));
	}
	for (int32 Index = 0; Index < Object.Coordinates.Num(); ++Index)
	{
		PixelAt(PositionFrames + Index / Object.VertexCount, Index % Object.VertexCount) =
			FFloat16Color(FLinearColor(Object.Coordinates[Index].X, Object.Coordinates[Index].Y, 0.0f, 1.0f));
	}
	SaveHalfTexture(DataObjectPath, Width, Height, Pixels);

	FMeshDescription Description;
	FStaticMeshAttributes Attributes(Description);
	Attributes.Register();
	Attributes.GetVertexInstanceUVs().SetNumChannels(2);
	const FPolygonGroupID Group = Description.CreatePolygonGroup();
	Attributes.GetPolygonGroupMaterialSlotNames()[Group] = TEXT("Effect");
	TArray<FVertexInstanceID> Instances;
	for (int32 Vertex = 0; Vertex < Object.VertexCount; ++Vertex)
	{
		const FVertexID Id = Description.CreateVertex();
		const FVector3f& Place = Object.Positions[Vertex];
		Attributes.GetVertexPositions()[Id] = FVector3f(-Place.X, Place.Y, Place.Z);
		const FVertexInstanceID Instance = Description.CreateVertexInstance(Id);
		Attributes.GetVertexInstanceNormals()[Instance] = FVector3f::UpVector;
		Attributes.GetVertexInstanceTangents()[Instance] = FVector3f::ForwardVector;
		Attributes.GetVertexInstanceBinormalSigns()[Instance] = 1.0f;
		Attributes.GetVertexInstanceColors()[Instance] = FVector4f(1.0f, 1.0f, 1.0f, 1.0f);
		Attributes.GetVertexInstanceUVs().Set(Instance, 0, Object.Coordinates[Vertex]);
		Attributes.GetVertexInstanceUVs().Set(Instance, 1, FVector2f(static_cast<float>(Vertex), 0.0f));
		Instances.Add(Instance);
	}
	for (int32 Corner = 0; Corner + 2 < Object.Triangles.Num(); Corner += 3)
	{
		const int32 A = Object.Triangles[Corner];
		const int32 B = Object.Triangles[Corner + 1];
		const int32 C = Object.Triangles[Corner + 2];
		if (A != B && B != C && A != C) { Description.CreateTriangle(Group, {Instances[A], Instances[B], Instances[C]}); }
	}

	auto* Mesh = NewObject<UStaticMesh>(CreatePackage(*FPackageName::ObjectPathToPackageName(MeshObjectPath)),
		*FPackageName::ObjectPathToObjectName(MeshObjectPath), RF_Public | RF_Standalone | RF_Transactional);
	Mesh->GetStaticMaterials().Emplace(LoadMasterMaterial(true, false), TEXT("Effect"), TEXT("Effect"));
	FStaticMeshSourceModel& Source = Mesh->AddSourceModel();
	Source.BuildSettings.bRecomputeNormals = false;
	Source.BuildSettings.bRecomputeTangents = false;
	Source.BuildSettings.bRemoveDegenerates = false;
	Source.BuildSettings.bGenerateLightmapUVs = false;
	Source.BuildSettings.bUseFullPrecisionUVs = true;
	*Mesh->CreateMeshDescription(0) = MoveTemp(Description);
	Mesh->CommitMeshDescription(0);
	const FBox3f First(Object.Positions.GetData(), Object.VertexCount);
	const float Reach = FMath::Max3(FMath::Abs(Bounds.Min.GetAbsMax()), FMath::Abs(Bounds.Max.GetAbsMax()), 1.0f);
	Mesh->SetPositiveBoundsExtension(FVector(FMath::Max(0.0f, Reach - First.GetExtent().GetMin())));
	Mesh->SetNegativeBoundsExtension(Mesh->GetPositiveBoundsExtension());
	Mesh->Build(true);
	SaveGenerated(Mesh);
	return true;
}
