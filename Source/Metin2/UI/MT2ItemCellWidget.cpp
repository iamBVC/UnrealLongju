/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "UI/MT2ItemCellWidget.h"

#include "Components/Image.h"
#include "Engine/Texture2D.h"
#include "Items/MT2ItemTemplate.h"

void UMT2ItemCellWidget::SetItem(const UMT2ItemTemplate* Template)
{
	const int32 Height = Template ? Template->InventorySize : 1;
	SecondSlotImage->SetVisibility(Height > 1 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	ThirdSlotImage->SetVisibility(Height > 2 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	UTexture2D* Icon = Template ? Template->Icon.LoadSynchronous() : nullptr;
	// Only the picture changes; the size is that of the Blueprint.
	IconImage->SetBrushResourceObject(Icon);
	IconImage->SetVisibility(Icon ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
}
