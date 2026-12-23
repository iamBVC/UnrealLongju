/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "UI/MT2ItemDropDialogWidget.h"
#include "Config/MT2GameplaySettings.h"
#include "Items/Templates/MT2ItemMetinSocketActionTemplate.h"
#include "Items/Templates/MT2ItemUseTemplate.h"

#include "Items/MT2AccessorySocketRules.h"
#include "UI/MT2ItemTooltipWidget.h"
#include "Components/CanvasPanelSlot.h"

#include "Characters/MT2PlayerCharacter.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Items/MT2ItemTemplate.h"
#include "Items/MT2ItemUtils.h"
#include "UI/MT2BoardWidget.h"

void UMT2ItemDropDialogWidget::NativeConstruct()
{
	Super::NativeConstruct();
	BoardWidget->InitializeBoard(FVector2D(340.0f, 105.0f));
	ConfirmButton->OnClicked.AddUniqueDynamic(this, &UMT2ItemDropDialogWidget::HandleConfirmClicked);
	CancelButton->OnClicked.AddUniqueDynamic(this, &UMT2ItemDropDialogWidget::HandleCancelClicked);
}

void UMT2ItemDropDialogWidget::OpenDropDialog(
	int32 InventorySlot, int32 Vnum, int32 Count)
{
	PendingAccessoryConfirmation = 0;
	SetDialogHeight(105);
	bPendingMetinAttach = false;
	bPendingMetinSocketItem = false;
	bPendingTargetEquipped = false;
	PendingTargetSlot = INDEX_NONE;
	PendingInventorySlot = InventorySlot;
	PendingVnum = Vnum;
	PendingCount = FMath::Max(Count, 1);

	const UMT2ItemTemplate* Template = MT2ItemUtils::ResolveTemplate(this, Vnum);
	const FText ItemName = MT2ItemUtils::GetDisplayName(Template, Vnum);
	MessageText->SetText(FText::Format(
		NSLOCTEXT("MT2", "DropItemQuestion", "Do you want to drop {0} {1}?"),
		ItemName, FText::AsNumber(PendingCount)));
	SetVisibility(ESlateVisibility::Visible);
}

void UMT2ItemDropDialogWidget::OpenMetinAttachDialog(
	int32 StoneSlot, int32 TargetSlot, bool bTargetEquipped,
	const FMT2ItemSlot& Stone, const FMT2ItemSlot& Target,
	const FText& StoneName, const FText& TargetName)
{
	PendingAccessoryConfirmation = 0;
	SetDialogHeight(105);
	bPendingMetinAttach = true;
	PendingMetinSocketSource = Stone;
	PendingMetinSocketTarget = Target;
	bPendingMetinSocketItem = false;
	bPendingTargetEquipped = bTargetEquipped;
	PendingInventorySlot = StoneSlot;
	PendingTargetSlot = TargetSlot;
	PendingVnum = 0;
	PendingCount = 1;
	MessageText->SetText(FText::Format(
		NSLOCTEXT("MT2", "AttachMetinQuestion",
			"Attach {0} to {1}?\nThe stone is consumed even if attachment fails."),
		StoneName, TargetName));
	SetVisibility(ESlateVisibility::Visible);
}

void UMT2ItemDropDialogWidget::OpenMetinSocketItemDialog(
	int32 SourceSlot, int32 TargetSlot, bool bTargetEquipped,
	const FMT2ItemSlot& Source, const FMT2ItemSlot& Target)
{
	const UMT2ItemMetinSocketActionTemplate* SocketItem = Cast<UMT2ItemMetinSocketActionTemplate>(
		MT2ItemUtils::ResolveTemplate(this, Source.Vnum));
	const UMT2ItemTemplate* TargetTemplate =
		MT2ItemUtils::ResolveTemplate(this, Target.Vnum);
	if (!SocketItem || !TargetTemplate)
	{
		return;
	}

	const FText Message = SocketItem->GetConfirmationText(
		MT2ItemUtils::GetDisplayName(SocketItem, Source.Vnum),
		MT2ItemUtils::GetDisplayName(TargetTemplate, Target.Vnum));

	PendingAccessoryConfirmation = 0;
	SetDialogHeight(150);
	bPendingMetinAttach = false;
	bPendingMetinSocketItem = true;
	bPendingTargetEquipped = bTargetEquipped;
	PendingInventorySlot = SourceSlot;
	PendingTargetSlot = TargetSlot;
	PendingVnum = 0;
	PendingCount = 1;
	PendingMetinSocketSource = Source;
	PendingMetinSocketTarget = Target;
	MessageText->SetText(Message);
	SetVisibility(ESlateVisibility::Visible);
}

void UMT2ItemDropDialogWidget::SetDialogHeight(float Height)
{
	ConfirmButton->SetIsEnabled(true);
	BoardWidget->InitializeBoard(FVector2D(340,Height));
	if (auto* CanvasSlot = Cast<UCanvasPanelSlot>(BoardWidget->Slot)) { CanvasSlot->SetSize(FVector2D(340,Height)); CanvasSlot->SetPosition(FVector2D(-170,-FMath::CeilToFloat(Height/2))); }
	// questiondialog.py: message and buttons 14 pixels above and 21 below the middle; higher boards for longer messages.
	if (auto* CanvasSlot = Cast<UCanvasPanelSlot>(MessageText->Slot)) { CanvasSlot->SetAutoSize(true); CanvasSlot->SetPosition(FVector2D(0,-14)); }
	MessageText->SetWrapTextAt(310.0f);
	for (auto* Button : {ConfirmButton.Get(),CancelButton.Get()})
	{
		if (auto* CanvasSlot = Cast<UCanvasPanelSlot>(Button->Slot)) { auto Position=CanvasSlot->GetPosition(); Position.Y=FMath::FloorToFloat(Height/2)-42; CanvasSlot->SetPosition(Position); }
	}
}

void UMT2ItemDropDialogWidget::OpenAccessoryDialog(int32 SourceSlot, int32 TargetSlot, bool bTargetEquipped,
	const FMT2ItemSlot& Source, const FMT2ItemSlot& Target)
{
	auto* Player = Cast<AMT2PlayerCharacter>(GetOwningPlayerPawn());
	const auto* Material = Cast<UMT2ItemUseTemplate>(MT2ItemUtils::ResolveTemplate(this,Source.Vnum));
	const auto* TargetTemplate = MT2ItemUtils::ResolveTemplate(this,Target.Vnum);
	const auto State = MT2AccessorySockets::Normalize(Target.GetAccessorySockets());
	const bool bOpening = Material && Material->UseSubType == EMT2UseSubType::AddAccessorySocket;
	const bool bValid = Player && MT2AccessorySockets::Compatible(Material,TargetTemplate) &&
		(bOpening ? State.MaximumGrade < 3 : State.CurrentGrade < State.MaximumGrade);
	PendingAccessoryConfirmation = Player ? Player->NewAccessoryConfirmationId() : 0;
	PendingInventorySlot = SourceSlot; PendingTargetSlot = TargetSlot; bPendingTargetEquipped = bTargetEquipped;
	PendingAccessorySource = Source; PendingAccessoryTarget = Target; bPendingMetinAttach = false;
	bPendingMetinSocketItem = false;
	FString Text;
	if (!bValid) { Text = TEXT("This material is incompatible, or the accessory has no available socket. Nothing will be consumed."); }
	else
	{
		Text = FString::Printf(TEXT("Use %s on %s?\nSuccess: %d%%. One material is consumed even on failure.\n"),
			*MT2ItemUtils::GetDisplayName(Material,Source.Vnum).ToString(),*MT2ItemUtils::GetDisplayName(TargetTemplate,Target.Vnum).ToString(),
			bOpening ? 50 : MT2AccessorySockets::InsertionChance(State.CurrentGrade));
		if (bOpening) { Text += TEXT("Opens one permanent socket. No combat bonus until filled."); }
		else
		{
			const FString Gains=UMT2ItemTooltipWidget::AccessoryBonusLines(TargetTemplate,State.CurrentGrade,State.CurrentGrade+1);
			Text += Gains.IsEmpty() ? TEXT("No intrinsic stat gain.") : Gains;
			Text += FString::Printf(TEXT("\nNew grade wear time: %d hours (equipped only)."),MT2AccessorySockets::Duration(State.CurrentGrade+1)/3600);
		}
	}
	SetDialogHeight(240);
	MessageText->SetText(FText::FromString(Text));
	ConfirmButton->SetIsEnabled(bValid);
	SetVisibility(ESlateVisibility::Visible);
}

void UMT2ItemDropDialogWidget::HandleConfirmClicked()
{
	if (PendingAccessoryConfirmation)
	{
		auto* Character = Cast<AMT2PlayerCharacter>(GetOwningPlayerPawn());
		const uint32 Id = PendingAccessoryConfirmation;
		const int32 SourceSlot = PendingInventorySlot, TargetSlot = PendingTargetSlot;
		const bool bEquipped = bPendingTargetEquipped;
		const FMT2ItemSlot Source = PendingAccessorySource, Target = PendingAccessoryTarget;
		CloseDialog();
		if (Character) { Character->ServerApplyAccessoryMaterial(Id,SourceSlot,TargetSlot,bEquipped,Source,Target); }
		return;
	}
	if (bPendingMetinSocketItem)
	{
		AMT2PlayerCharacter* Character = Cast<AMT2PlayerCharacter>(GetOwningPlayerPawn());
		const int32 SourceSlot = PendingInventorySlot;
		const int32 TargetSlot = PendingTargetSlot;
		const bool bEquipped = bPendingTargetEquipped;
		const FMT2ItemSlot Source = PendingMetinSocketSource;
		const FMT2ItemSlot Target = PendingMetinSocketTarget;
		CloseDialog();
		if (Character)
		{
			Character->ServerApplyMetinSocketItem(
				SourceSlot, TargetSlot, bEquipped, Source, Target);
		}
		return;
	}
	if (AMT2PlayerCharacter* Character = Cast<AMT2PlayerCharacter>(GetOwningPlayerPawn()))
	{
		if (bPendingMetinAttach)
		{
			Character->ServerApplyMetinStone(
				PendingInventorySlot, PendingTargetSlot, bPendingTargetEquipped,
				PendingMetinSocketSource, PendingMetinSocketTarget);
		}
		else
		{
			Character->ServerDropInventoryItem(PendingInventorySlot, PendingCount);
		}
	}
	CloseDialog();
}

void UMT2ItemDropDialogWidget::HandleCancelClicked()
{
	CloseDialog();
}

void UMT2ItemDropDialogWidget::CloseDialog()
{
	PendingAccessoryConfirmation = 0;
	PendingAccessorySource = {}; PendingAccessoryTarget = {};
	PendingMetinSocketSource = {}; PendingMetinSocketTarget = {};
	ConfirmButton->SetIsEnabled(true);
	PendingInventorySlot = INDEX_NONE;
	PendingVnum = 0;
	PendingCount = 0;
	PendingTargetSlot = INDEX_NONE;
	bPendingMetinAttach = false;
	bPendingMetinSocketItem = false;
	bPendingTargetEquipped = false;
	RemoveFromParent();
}
