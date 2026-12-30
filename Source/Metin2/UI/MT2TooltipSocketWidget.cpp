/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "UI/MT2TooltipSocketWidget.h"

#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"

void UMT2TooltipSocketWidget::SetSocket(bool bGold, UTexture2D* Icon, const FString& Name, const FString& Bonuses, const FString& Penalties, const FString& Remaining)
{
	const auto Show = [](UWidget* Widget, bool bShow) { Widget->SetVisibility(bShow ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed); };
	const auto Write = [&Show](UTextBlock* Line, const FString& Text)
	{
		Line->SetText(FText::FromString(Text));
		Show(Line, !Text.IsEmpty());
	};
	Show(SilverFrame, !bGold);
	Show(GoldFrame, bGold);
	IconImage->SetBrushResourceObject(Icon);
	Show(IconImage, Icon != nullptr);
	Write(NameText, Name);
	Write(BonusText, Bonuses);
	Write(PenaltyText, Penalties);
	Write(RemainingText, Remaining);
}
