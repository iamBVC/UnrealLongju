/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "CoreMinimal.h"
#include "UI/MT2UserWidget.h"
#include "MT2QuestDialogOptionWidget.generated.h"

class UButton;
class UTextBlock;

// One of the answers of the quest dialog.
UCLASS(Abstract)
class METIN2_API UMT2QuestDialogOptionWidget : public UMT2UserWidget
{
	GENERATED_BODY()

public:
	void SetOption(const FText& Text, TFunction<void()> OnChosen);

protected:
	virtual void NativeOnInitialized() override;

private:
	UFUNCTION() void HandleClicked();

	UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> OptionButton;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UTextBlock> OptionText;

	TFunction<void()> Chosen;
};
