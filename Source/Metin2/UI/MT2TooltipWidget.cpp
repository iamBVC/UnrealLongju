/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "UI/MT2TooltipWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

void UMT2TooltipWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (const UVerticalBoxSlot* Example = Cast<UVerticalBoxSlot>(LineText->Slot))
	{
		LinePadding = Example->GetPadding();
		LineAlignment = Example->GetHorizontalAlignment();
	}
	LinesBox->ClearChildren();
}

void UMT2TooltipWidget::AddLine(const FString& Text, const FLinearColor& Color)
{
	UTextBlock* Line = NewObject<UTextBlock>(WidgetTree, LineText->GetClass(), NAME_None, RF_Transactional, LineText);
	Line->SetText(FText::FromString(Text));
	Line->SetColorAndOpacity(Color);
	UVerticalBoxSlot* Place = LinesBox->AddChildToVerticalBox(Line);
	Place->SetPadding(LinePadding);
	Place->SetHorizontalAlignment(LineAlignment);
}

void UMT2TooltipWidget::AddSpace()
{
	USpacer* Spacer = WidgetTree->ConstructWidget<USpacer>();
	Spacer->SetSize(FVector2D(1.0, SectionSpacing));
	LinesBox->AddChildToVerticalBox(Spacer);
}
