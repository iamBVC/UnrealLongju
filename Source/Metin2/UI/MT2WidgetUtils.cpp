/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "UI/MT2WidgetUtils.h"

#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/Widget.h"
#if WITH_EDITOR
#include "Editor/WidgetCompilerLog.h"
#endif

bool MT2WidgetUtils::PlaceOver(UWidget* ReferenceWidget, UWidget* OverlayWidget, int32 ZOrder)
{
	if (!ReferenceWidget || !OverlayWidget)
	{
		return false;
	}
	if (UOverlay* Overlay = Cast<UOverlay>(ReferenceWidget->GetParent()))
	{
		if (UOverlaySlot* Slot = Overlay->AddChildToOverlay(OverlayWidget))
		{
			Slot->SetHorizontalAlignment(HAlign_Fill);
			Slot->SetVerticalAlignment(VAlign_Fill);
			return true;
		}
	}
	if (UCanvasPanel* Canvas = Cast<UCanvasPanel>(ReferenceWidget->GetParent()))
	{
		const UCanvasPanelSlot* ReferenceSlot = Cast<UCanvasPanelSlot>(ReferenceWidget->Slot);
		if (UCanvasPanelSlot* Slot = Canvas->AddChildToCanvas(OverlayWidget))
		{
			Slot->SetAnchors(ReferenceSlot ? ReferenceSlot->GetAnchors() : FAnchors(0.0f));
			Slot->SetPosition(ReferenceSlot ? ReferenceSlot->GetPosition() : FVector2D::ZeroVector);
			Slot->SetSize(ReferenceSlot ? ReferenceSlot->GetSize() : FVector2D(32.0f));
			Slot->SetZOrder(ZOrder);
			return true;
		}
	}
	return false;
}

FName MT2WidgetUtils::GetNumberedName(const TCHAR* Prefix, int32 Index)
{
	return FName(*FString::Printf(TEXT("%s%02d"), Prefix, Index));
}

#if WITH_EDITOR
void MT2WidgetUtils::ValidateNumbered(const UWidgetTree& Tree, const UClass* Class, const TCHAR* Prefix, int32 Count, IWidgetCompilerLog& CompileLog)
{
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const UWidget* Widget = Tree.FindWidget(GetNumberedName(Prefix, Index));
		if (!Widget || !Widget->IsA(Class))
		{
			CompileLog.Error(FText::Format(NSLOCTEXT("MT2UI", "MissingNumberedWidget", "The widget needs a {0} called {1}."),
				Class->GetDisplayNameText(), FText::FromName(GetNumberedName(Prefix, Index))));
		}
	}
}
#endif
