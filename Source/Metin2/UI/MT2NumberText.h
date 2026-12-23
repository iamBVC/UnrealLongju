/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "CoreMinimal.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "MT2NumberText.generated.h"

class SMT2NumberText;

// The amounts in the slots of the old client (CNumberLine): 5x7 digit pictures of taskbar.dds plus the letters
// m, g and p of the skill grades. It is a text block so the slot Blueprints keep binding their CountText.
UCLASS(meta = (DisplayName = "MT2 Number Text"))
class METIN2_API UMT2NumberText : public UTextBlock
{
	GENERATED_BODY()

public:
	virtual void SetText(FText InText) override;
	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	UPROPERTY(Transient) TObjectPtr<UTexture2D> Digits;
	TSharedPtr<SMT2NumberText> Number;
};
