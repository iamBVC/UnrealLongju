/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "UI/MT2AtlasButton.h"

#include "Engine/Texture2D.h"

void UMT2AtlasButton::SetAtlasRegions(UTexture2D* InTexture, const FMT2AtlasRect& InNormal, const FMT2AtlasRect& InHovered, const FMT2AtlasRect& InPressed)
{
	AtlasTexture = InTexture;
	NormalRegion = InNormal;
	HoveredRegion = InHovered;
	PressedRegion = InPressed;
	RefreshAtlasStyle();
}

void UMT2AtlasButton::SetHeld(bool bInHeld)
{
	bHeld = bInHeld;
	RefreshAtlasStyle();
}

void UMT2AtlasButton::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	RefreshAtlasStyle();
}

void UMT2AtlasButton::RefreshAtlasStyle()
{
	if (!AtlasTexture || !NormalRegion.IsValid())
	{
		return;
	}

	const FMT2AtlasRect& Down = PressedRegion.IsValid() ? PressedRegion : NormalRegion;
	FButtonStyle AtlasStyle = GetStyle();
	AtlasStyle.SetNormal(MakeStateBrush(AtlasStyle.Normal, bHeld ? Down : NormalRegion));
	AtlasStyle.SetHovered(MakeStateBrush(AtlasStyle.Hovered, bHeld ? Down : HoveredRegion.IsValid() ? HoveredRegion : NormalRegion));
	AtlasStyle.SetPressed(MakeStateBrush(AtlasStyle.Pressed, Down));
	if (bUseDisabledRegion && DisabledRegion.IsValid())
	{
		AtlasStyle.SetDisabled(MakeStateBrush(AtlasStyle.Disabled, DisabledRegion));
	}
	else
	{
		// Slate dims whatever cannot be used.
		AtlasStyle.SetDisabled(AtlasStyle.Normal);
	}
	SetStyle(AtlasStyle);
}

FSlateBrush UMT2AtlasButton::MakeStateBrush(const FSlateBrush& SourceBrush, const FMT2AtlasRect& Region) const
{
	FSlateBrush Result = SourceBrush;
	Result.SetResourceObject(AtlasTexture);
	// The default style of a button made by a program is a rounded box with an outline.
	if (Result.DrawAs == ESlateBrushDrawType::RoundedBox)
	{
		Result.DrawAs = ESlateBrushDrawType::Image;
		Result.TintColor = FLinearColor::White;
	}
	const float TextureWidth = FMath::Max(1, AtlasTexture->GetImportedSize().X);
	const float TextureHeight = FMath::Max(1, AtlasTexture->GetImportedSize().Y);
	Result.SetUVRegion(FBox2f(
		FVector2f(Region.X / TextureWidth, Region.Y / TextureHeight),
		FVector2f((Region.X + Region.Width) / TextureWidth, (Region.Y + Region.Height) / TextureHeight)));
	if (bUseRegionAsImageSize)
	{
		Result.ImageSize = FVector2D(Region.Width, Region.Height);
	}
	return Result;
}
