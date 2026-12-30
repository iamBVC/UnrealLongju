/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "UI/MT2PrivateShopSignComponent.h"

#include "Characters/MT2PlayerCharacter.h"
#include "Components/TextBlock.h"
#include "InputCoreTypes.h"
#include "UI/MT2WidgetUtils.h"

void UMT2PrivateShopSignWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetVisibility(ESlateVisibility::Visible);
}

void UMT2PrivateShopSignWidget::SetSign(const FString& Sign)
{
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
		Board = MT2WidgetUtils::CreateFromBlueprint<UMT2PrivateShopSignWidget>(Controller, TEXT("UI_MT2PrivateShopSign"));
		if (!Board) { return; }
		Board->Shopkeeper = GetOwner();
		SetWidget(Board);
	}
	Board->SetSign(Sign);
}
