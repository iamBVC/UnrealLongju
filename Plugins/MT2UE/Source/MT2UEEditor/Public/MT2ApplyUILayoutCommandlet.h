/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "Commandlets/Commandlet.h"
#include "MT2ApplyUILayoutCommandlet.generated.h"

/**
 * Gives the UI Blueprints the layout of the original windows: -Layout=<file from Scripts/LegacyUI/unreal.py>.
 * Named widgets are moved and restyled in place, so the bindings of the native classes stay valid.
 */
UCLASS()
class UMT2ApplyUILayoutCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	UMT2ApplyUILayoutCommandlet();
	virtual int32 Main(const FString& Params) override;
};
