/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Config/MT2PathSettings.h"
#include "CoreMinimal.h"

class IWidgetCompilerLog;
class UWidget;

namespace MT2WidgetUtils
{
	// Adds OverlayWidget over ReferenceWidget while preserving Blueprint-authored panel geometry.
	METIN2_API bool PlaceOver(UWidget* ReferenceWidget, UWidget* OverlayWidget, int32 ZOrder = 20);

	// A widget of the Blueprint the path settings name, for the ones that are not placed in another Blueprint.
	template <typename T>
	T* CreateFromBlueprint(APlayerController* Controller, FName PathKey)
	{
		UClass* Class = Controller ? LoadClass<T>(nullptr, UMT2PathSettings::Path(PathKey)) : nullptr;
		return Class ? CreateWidget<T>(Controller, Class) : nullptr;
	}

	// Widgets that differ only by their number are called Prefix00, Prefix01 and so on in the Blueprint.
	METIN2_API FName GetNumberedName(const TCHAR* Prefix, int32 Index);

	template <typename T>
	void FindNumbered(const UWidgetTree& Tree, const TCHAR* Prefix, int32 Count, TArray<TObjectPtr<T>>& OutWidgets)
	{
		for (int32 Index = 0; Index < Count; ++Index) { OutWidgets.Add(CastChecked<T>(Tree.FindWidget(GetNumberedName(Prefix, Index)))); }
	}

#if WITH_EDITOR
	// A Blueprint without one of them does not compile, as with any other bound widget.
	METIN2_API void ValidateNumbered(const UWidgetTree& Tree, const UClass* Class, const TCHAR* Prefix, int32 Count, IWidgetCompilerLog& CompileLog);
#endif
}
