/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "UI/MT2QuestDialogOptionWidget.h"

#include "Components/Button.h"
#include "Components/TextBlock.h"

void UMT2QuestDialogOptionWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	OptionButton->OnClicked.AddUniqueDynamic(this, &UMT2QuestDialogOptionWidget::HandleClicked);
}

void UMT2QuestDialogOptionWidget::SetOption(const FText& Text, TFunction<void()> OnChosen)
{
	OptionText->SetText(Text);
	Chosen = MoveTemp(OnChosen);
}

void UMT2QuestDialogOptionWidget::HandleClicked()
{
	if (Chosen) { Chosen(); }
}
