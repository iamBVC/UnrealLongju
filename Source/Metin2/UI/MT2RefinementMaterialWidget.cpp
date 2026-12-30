/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "UI/MT2RefinementMaterialWidget.h"

#include "Components/TextBlock.h"
#include "UI/MT2ItemCellWidget.h"

void UMT2RefinementMaterialWidget::SetMaterial(const UMT2ItemTemplate* Template, const FText& Text, bool bAvailable)
{
	ItemCell->SetItem(Template);
	NameText->SetText(Text);
	if (!bAvailable) { NameText->SetColorAndOpacity(MissingColor); }
}
