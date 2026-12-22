/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "UI/MT2PrivateShopSignComponent.h"

#include "Blueprint/WidgetTree.h"
#include "Characters/MT2PlayerCharacter.h"
#include "Components/TextBlock.h"
#include "InputCoreTypes.h"
#include "UI/MT2UIStyle.h"

TSharedRef<SWidget> UMT2PrivateShopSignWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		SignText = FMT2UIStyle::Label(*WidgetTree, FText::GetEmpty(), 9);
		WidgetTree->RootWidget = FMT2UIStyle::ThinBoard(*WidgetTree, SignText, FMargin(10.0f, 3.0f));
		SetVisibility(ESlateVisibility::Visible);
	}
	return Super::RebuildWidget();
}

void UMT2PrivateShopSignWidget::SetSign(const FString& Sign)
{
	TakeWidget();
	SignText->SetText(FText::FromString(Sign));
}

FReply UMT2PrivateShopSignWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	auto* Visitor = Cast<AMT2PlayerCharacter>(GetOwningPlayerPawn());
	if (!Visitor || InMouseEvent.GetEffectingButton() != EKeys::LeftMouseButton)
	{
		return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	}
	Visitor->RequestVisitShop(Cast<AMT2PlayerCharacter>(Shopkeeper.Get()));
	return FReply::Handled();
}

UMT2PrivateShopSignComponent::UMT2PrivateShopSignComponent()
{
	SetWidgetSpace(EWidgetSpace::Screen);
	SetDrawAtDesiredSize(true);
	SetPivot(FVector2D(0.5, 0.0));
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetGenerateOverlapEvents(false);
	SetWindowFocusable(false);
	SetIsReplicated(false);
}

void UMT2PrivateShopSignComponent::SetSign(const FString& Sign)
{
	SetVisibility(!Sign.IsEmpty());
	APlayerController* Controller = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (Sign.IsEmpty() || !Controller || !Controller->IsLocalController()) { return; }
	auto* Board = Cast<UMT2PrivateShopSignWidget>(GetWidget());
	if (!Board)
	{
		Board = CreateWidget<UMT2PrivateShopSignWidget>(Controller, UMT2PrivateShopSignWidget::StaticClass());
		if (!Board) { return; }
		Board->Shopkeeper = GetOwner();
		SetWidget(Board);
	}
	Board->SetSign(Sign);
}
