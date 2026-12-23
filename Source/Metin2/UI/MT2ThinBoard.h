/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "Styling/SlateBrush.h"
#include "MT2ThinBoard.generated.h"

// ui.py ThinBoard at any size: 16 px corners, repeated edge lines and a black half transparent middle.
UCLASS(meta = (DisplayName = "MT2 Thin Board"))
class METIN2_API UMT2ThinBoard : public UWidget
{
	GENERATED_BODY()

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	UPROPERTY(Transient) TArray<FSlateBrush> Pieces;
};
