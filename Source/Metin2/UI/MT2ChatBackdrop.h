/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "MT2ChatBackdrop.generated.h"

class SMT2ChatBackdrop;

// What uichat.py draws behind the chat: a shade that grows towards the last line, or an even one while writing.
UCLASS(meta = (DisplayName = "MT2 Chat Backdrop"))
class METIN2_API UMT2ChatBackdrop : public UWidget
{
	GENERATED_BODY()

public:
	void SetWriting(bool bInWriting);
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	bool bWriting = false;
	TSharedPtr<SMT2ChatBackdrop> Backdrop;
};
