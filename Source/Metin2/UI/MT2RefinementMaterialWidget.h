/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "CoreMinimal.h"
#include "UI/MT2UserWidget.h"
#include "MT2RefinementMaterialWidget.generated.h"

class UMT2ItemCellWidget;
class UMT2ItemTemplate;
class UTextBlock;

// A material the refinement dialog asks for.
UCLASS(Abstract)
class METIN2_API UMT2RefinementMaterialWidget : public UMT2UserWidget
{
	GENERATED_BODY()

public:
	void SetMaterial(const UMT2ItemTemplate* Template, const FText& Text, bool bAvailable);

private:
	// Used instead of the colour of NameText when the player does not have enough of it.
	UPROPERTY(EditAnywhere, Category = "Refinement")
	FLinearColor MissingColor = FLinearColor::FromSRGBColor(FColor(230, 121, 118));

	UPROPERTY(meta = (BindWidget)) TObjectPtr<UMT2ItemCellWidget> ItemCell;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UTextBlock> NameText;
};
