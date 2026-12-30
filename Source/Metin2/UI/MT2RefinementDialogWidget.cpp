/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "UI/MT2RefinementDialogWidget.h"

#include "Characters/MT2PlayerCharacter.h"
#include "Components/Button.h"
#include "Components/ContentWidget.h"
#include "Components/TextBlock.h"
#include "Core/MT2VnumRegistrySubsystem.h"
#include "Engine/GameInstance.h"
#include "InputCoreTypes.h"
#include "Items/MT2InventoryComponent.h"
#include "Items/MT2ItemTemplate.h"
#include "Items/MT2ItemUtils.h"
#include "Items/Templates/MT2ItemRefinementScrollTemplate.h"
#include "Npcs/MT2Npc.h"
#include "Player/MT2PlayerState.h"
#include "UI/MT2ItemCellWidget.h"
#include "UI/MT2ItemTooltipWidget.h"
#include "UI/MT2RefinementMaterialWidget.h"
#include "UI/MT2TitleBarWidget.h"

void UMT2RefinementDialogWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	CostColor = CostText->GetColorAndOpacity();
	TitleBarWidget->OnCloseClicked.AddUniqueDynamic(this, &UMT2RefinementDialogWidget::HandleCancelClicked);
	ConfirmButton->OnClicked.AddUniqueDynamic(this, &UMT2RefinementDialogWidget::HandleConfirmClicked);
	CancelButton->OnClicked.AddUniqueDynamic(this, &UMT2RefinementDialogWidget::HandleCancelClicked);
	SetIsFocusable(true);
	SetVisibility(ESlateVisibility::Collapsed);
}

void UMT2RefinementDialogWidget::OpenRefinement(
	int32 TargetSlot, int32 ScrollSlot, AMT2Npc* Blacksmith)
{
	PendingTargetSlot = TargetSlot;
	PendingScrollSlot = ScrollSlot;
	PendingBlacksmith = Blacksmith;
	RebuildPreview();
	SetVisibility(ESlateVisibility::Visible);

	if (!bInteractionLocked)
	{
		if (AMT2PlayerCharacter* Player =
			Cast<AMT2PlayerCharacter>(GetOwningPlayerPawn()))
		{
			Player->SetInteractionUIOpen(true);
			bInteractionLocked = true;
		}
	}
	SetKeyboardFocus();
}

void UMT2RefinementDialogWidget::RebuildPreview()
{
	ResultCell->SetVisibility(ESlateVisibility::Collapsed);
	ResultTooltip->ClearChildren();
	MaterialsBox->ClearChildren();
	CostText->SetText(FText::GetEmpty());

	AMT2PlayerCharacter* Player = Cast<AMT2PlayerCharacter>(GetOwningPlayerPawn());
	UMT2InventoryComponent* Inventory = Player ? Player->GetInventoryComponent() : nullptr;
	if (!Inventory)
	{
		ConfirmButton->SetIsEnabled(false);
		return;
	}
	const TArray<FMT2ItemSlot>& Slots = Inventory->GetSlots();
	if (!Slots.IsValidIndex(PendingTargetSlot) || Slots[PendingTargetSlot].IsEmpty())
	{
		ConfirmButton->SetIsEnabled(false);
		return;
	}

	const FMT2ItemSlot& CurrentItem = Slots[PendingTargetSlot];
	const UMT2ItemTemplate* CurrentTemplate =
		Inventory->GetTemplateAtSlot(PendingTargetSlot);
	UGameInstance* GameInstance = GetGameInstance();
	UMT2VnumRegistrySubsystem* Registry = GameInstance
		? GameInstance->GetSubsystem<UMT2VnumRegistrySubsystem>() : nullptr;
	const UMT2ItemTemplate* FutureTemplate =
		CurrentTemplate && Registry
			? Registry->ResolveItemTemplateClass(
				CurrentTemplate->GetRefinedVnum()).GetDefaultObject() : nullptr;
	if (!CurrentTemplate || !FutureTemplate ||
		!CurrentTemplate->RefinementRecipe.IsValid())
	{
		ConfirmButton->SetIsEnabled(false);
		return;
	}

	const AMT2PlayerState* State = Player->GetPlayerState<AMT2PlayerState>();
	// The item as it will be.
	FMT2ItemSlot FutureItem = CurrentItem;
	FutureItem.Vnum = FutureTemplate->Vnum;
	ResultCell->SetItem(FutureTemplate);
	ResultCell->SetVisibility(ESlateVisibility::Visible);
	if (UMT2ItemTooltipWidget* Tooltip = UMT2ItemTooltipWidget::Create(GetOwningPlayer(), FutureTemplate, FutureItem.Count, State, -1,
		&FutureItem.GetBonuses(), &FutureItem.GetMetinSockets(), FutureItem.GetSkillVnum()))
	{
		ResultTooltip->SetContent(Tooltip);
	}

	const FMT2RefinementRecipe& Recipe = CurrentTemplate->RefinementRecipe;
	const int64 CurrentYang = State ? State->GetYang() : 0;
	CostText->SetText(
		FText::Format(NSLOCTEXT("MT2", "RefinementYang", "Costs for Advancement: {0} Yang"), FText::FromString(LexToString(Recipe.YangCost))));
	CostText->SetColorAndOpacity(CurrentYang >= Recipe.YangCost ? CostColor : FSlateColor(MissingColor));

	bool bHasMaterials = true;
	const auto CountAvailableMaterial =
		[&Slots, this](int32 Vnum)
	{
		int32 Total = 0;
		for (int32 SlotIndex = 0; SlotIndex < Slots.Num(); ++SlotIndex)
		{
			if (SlotIndex != PendingTargetSlot && SlotIndex != PendingScrollSlot &&
				!Slots[SlotIndex].IsEmpty() && Slots[SlotIndex].Vnum == Vnum)
			{
				Total += Slots[SlotIndex].Count;
			}
		}
		return Total;
	};
	const AMT2Npc* Npc = PendingBlacksmith.Get();
	const bool bMoneyOnly = PendingScrollSlot == INDEX_NONE && Npc && Npc->GetMobVnum() >= 20074 && Npc->GetMobVnum() <= 20076;
	if (!bMoneyOnly) for (const FMT2RefinementMaterial& Material : Recipe.Materials)
	{
		const int32 Owned = CountAvailableMaterial(Material.GetItemVnum());
		const UMT2ItemTemplate* MaterialTemplate = Registry
			? Registry->ResolveItemTemplateClass(Material.GetItemVnum()).GetDefaultObject() : nullptr;
		if (UMT2RefinementMaterialWidget* Row = MaterialClass ? CreateWidget<UMT2RefinementMaterialWidget>(GetOwningPlayer(), MaterialClass) : nullptr)
		{
			Row->SetMaterial(MaterialTemplate, FText::FromString(FString::Printf(TEXT("%s x %02d"),
				*MT2ItemUtils::GetDisplayName(MaterialTemplate, Material.GetItemVnum()).ToString(), Material.Count)), Owned >= Material.Count);
			Row->SetToolTip(MaterialTemplate ? UMT2ItemTooltipWidget::Create(GetOwningPlayer(), MaterialTemplate, Material.Count, State) : nullptr);
			MaterialsBox->AddChild(Row);
		}
		bHasMaterials &= Owned >= Material.Count;
	}

	const UMT2ItemRefinementScrollTemplate* Scroll = Registry &&
		PendingScrollSlot != INDEX_NONE && Slots.IsValidIndex(PendingScrollSlot)
			? Cast<UMT2ItemRefinementScrollTemplate>(
				Registry->ResolveItemTemplateClass(
					Slots[PendingScrollSlot].Vnum).GetDefaultObject()) : nullptr;
	const int32 Chance = Scroll ? Scroll->GetSuccessPercent(*CurrentTemplate)
		: FMath::Clamp(Recipe.SuccessPercent, 0, 100);
	ChanceText->SetText(FText::Format(
		NSLOCTEXT("MT2", "RefinementChance", "Chance for Advancement {0}%"),
		FText::AsNumber(Chance)));
	FailureText->SetText(Chance >= 100
		? FText::GetEmpty()
		: Scroll && Scroll->bKeepsLevelOnFailure
		? NSLOCTEXT("MT2", "RefinementUnchangedFailure",
			"Failure leaves the item unchanged.")
		: Scroll
		? NSLOCTEXT("MT2", "RefinementScrollFailure",
			"Failure lowers refinement by one level (never below +0).")
		: NSLOCTEXT("MT2", "RefinementBlacksmithFailure",
			"Failure destroys the item."));
	FailureText->SetVisibility(FailureText->GetText().IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	ConfirmButton->SetIsEnabled(
		State && CurrentYang >= Recipe.YangCost && bHasMaterials);
}

void UMT2RefinementDialogWidget::HandleConfirmClicked()
{
	if (AMT2PlayerCharacter* Player =
		Cast<AMT2PlayerCharacter>(GetOwningPlayerPawn()))
	{
		Player->ServerRefineInventoryItem(
			PendingTargetSlot, PendingScrollSlot, PendingBlacksmith.Get());
	}
	CloseDialog();
}

void UMT2RefinementDialogWidget::HandleCancelClicked()
{
	CloseDialog();
}

void UMT2RefinementDialogWidget::CloseDialog()
{
	if (bInteractionLocked)
	{
		if (AMT2PlayerCharacter* Player =
			Cast<AMT2PlayerCharacter>(GetOwningPlayerPawn()))
		{
			Player->SetInteractionUIOpen(false);
		}
		bInteractionLocked = false;
	}
	PendingTargetSlot = INDEX_NONE;
	PendingScrollSlot = INDEX_NONE;
	PendingBlacksmith.Reset();
	SetVisibility(ESlateVisibility::Collapsed);
}

void UMT2RefinementDialogWidget::NativeDestruct()
{
	if (bInteractionLocked)
	{
		if (AMT2PlayerCharacter* Player =
			Cast<AMT2PlayerCharacter>(GetOwningPlayerPawn()))
		{
			Player->SetInteractionUIOpen(false);
		}
		bInteractionLocked = false;
	}
	Super::NativeDestruct();
}

FReply UMT2RefinementDialogWidget::NativeOnPreviewKeyDown(
	const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Escape)
	{
		CloseDialog();
		return FReply::Handled();
	}
	return Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
}
