/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "UI/MT2RefinementDialogWidget.h"

#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Items/MT2ItemUtils.h"
#include "UI/MT2ThinBoard.h"
#include "UI/MT2TitleBarWidget.h"
#include "Items/Templates/MT2ItemRefinementScrollTemplate.h"


#include "Blueprint/WidgetTree.h"
#include "Characters/MT2PlayerCharacter.h"
#include "Config/MT2PathSettings.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/MT2VnumRegistrySubsystem.h"
#include "Engine/GameInstance.h"
#include "InputCoreTypes.h"
#include "Items/MT2InventoryComponent.h"
#include "Items/MT2ItemTemplate.h"
#include "Npcs/MT2Npc.h"
#include "Player/MT2PlayerState.h"
#include "UI/MT2ItemTooltipWidget.h"
#include "UI/MT2InventorySlotWidget.h"
#include "UI/MT2UIStyle.h"

namespace
{
	UTextBlock* AddLabel(UWidgetTree& Tree, UVerticalBox* Parent, const FText& Text, const FLinearColor& Color)
	{
		UTextBlock* Label = FMT2UIStyle::Label(Tree, Text);
		Label->SetColorAndOpacity(FSlateColor(Color));
		UVerticalBoxSlot* Slot = Parent->AddChildToVerticalBox(Label);
		Slot->SetPadding(FMargin(0.0f, 2.0f, 5.0f, 0.0f));
		Slot->SetHorizontalAlignment(HAlign_Center);
		return Label;
	}

	// The cell of an item with the empty slots under it.
	UWidget* ItemCell(UWidgetTree& Tree, const UMT2ItemTemplate* Template, UWidget* Tooltip)
	{
		const int32 Height = Template ? FMath::Clamp(Template->InventorySize, 1, 3) : 1;
		USizeBox* Box = Tree.ConstructWidget<USizeBox>();
		Box->SetWidthOverride(32.0f);
		Box->SetHeightOverride(32.0f * Height);
		UCanvasPanel* Cell = Tree.ConstructWidget<UCanvasPanel>();
		Box->AddChild(Cell);
		for (int32 Index = 0; Index < Height; ++Index)
		{
			FMT2UIStyle::Place(Cell, FMT2UIStyle::AtlasImage(Tree, FMT2UIStyle::LoadTexture(UMT2PathSettings::Path(TEXT("UI_PublicAtlas"))),
				FMT2AtlasRegion(0.0f, 348.0f, 32.0f, 380.0f)), FVector2D(0.0, 32.0 * Index), FVector2D(32.0));
		}
		if (UTexture2D* Icon = Template ? Template->Icon.LoadSynchronous() : nullptr)
		{
			FMT2UIStyle::Place(Cell, FMT2UIStyle::Image(Tree, Icon), FVector2D::ZeroVector, FVector2D(32.0, 32.0 * Height));
		}
		Box->SetToolTip(Tooltip);
		return Box;
	}
}

TSharedRef<SWidget> UMT2RefinementDialogWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(
			UCanvasPanel::StaticClass(), TEXT("RefinementRoot"));
		WidgetTree->RootWidget = Root;

		// uiscript/refinedialog.py: board and title bar; the rows push the lower part down.
		UOverlay* Window = WidgetTree->ConstructWidget<UOverlay>();
		FMT2UIStyle::Place(Root, Window, FVector2D(-400.0, 72.0), FVector2D::ZeroVector, FAnchors(1.0f, 0.0f))->SetAutoSize(true);
		const auto Fill = [Window](UWidget* Widget, const FMargin& Inset, EVerticalAlignment Vertical)
		{
			if (UOverlaySlot* Layer = Widget ? Window->AddChildToOverlay(Widget) : nullptr)
			{
				Layer->SetPadding(Inset);
				Layer->SetHorizontalAlignment(HAlign_Fill);
				Layer->SetVerticalAlignment(Vertical);
			}
		};
		// The board lets the mouse through; nothing behind it may be clicked.
		UBorder* Base = WidgetTree->ConstructWidget<UBorder>();
		Base->SetBrushColor(FLinearColor::Transparent);
		Fill(Base, FMargin(0.0f), VAlign_Fill);
		Fill(FMT2UIStyle::Board(*WidgetTree), FMargin(0.0f), VAlign_Fill);
		if (UMT2TitleBarWidget* TitleBar = FMT2UIStyle::TitleBar(*WidgetTree, NSLOCTEXT("MT2", "RefinementTitle", "Upgrades"), -1.0f))
		{
			TitleBar->OnCloseClicked.AddUniqueDynamic(this, &UMT2RefinementDialogWidget::HandleCancelClicked);
			USizeBox* TitleHeight = WidgetTree->ConstructWidget<USizeBox>();
			TitleHeight->SetHeightOverride(23.0f);
			TitleHeight->AddChild(TitleBar);
			Fill(TitleHeight, FMargin(8.0f, 8.0f, 7.0f, 0.0f), VAlign_Top);
		}

		UVerticalBox* Content = WidgetTree->ConstructWidget<UVerticalBox>(
			UVerticalBox::StaticClass(), TEXT("RefinementContent"));
		Fill(Content, FMargin(15.0f, 38.0f, 10.0f, 14.0f), VAlign_Top);
		ResultBox = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("RefinementResult"));
		Content->AddChildToVerticalBox(ResultBox)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 8.0f));
		MaterialsBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("RefinementMaterials"));
		Content->AddChildToVerticalBox(MaterialsBox);
		CostText = AddLabel(*WidgetTree, Content, FText::GetEmpty(), FMT2UIStyle::ScriptTextColor());
		ChanceText = AddLabel(*WidgetTree, Content, FText::GetEmpty(), FMT2UIStyle::ScriptTextColor());
		FailureText = AddLabel(*WidgetTree, Content, FText::GetEmpty(), UMT2ItemTooltipWidget::NegativeColor);

		UHorizontalBox* Buttons = WidgetTree->ConstructWidget<UHorizontalBox>(
			UHorizontalBox::StaticClass(), TEXT("RefinementButtons"));
		UVerticalBoxSlot* ButtonsSlot = Content->AddChildToVerticalBox(Buttons);
		ButtonsSlot->SetPadding(FMargin(0.0f, 9.0f, 5.0f, 0.0f));
		ButtonsSlot->SetHorizontalAlignment(HAlign_Center);
		ConfirmButton = FMT2UIStyle::MiddleButton(*WidgetTree, NSLOCTEXT("MT2", "RefineOk", "OK"));
		ConfirmButton->OnClicked.AddUniqueDynamic(this, &UMT2RefinementDialogWidget::HandleConfirmClicked);
		const auto AddButton = [this, Buttons](UButton* Button)
		{
			USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>();
			Size->SetWidthOverride(61.0f);
			Size->SetHeightOverride(21.0f);
			Size->AddChild(Button);
			return Buttons->AddChildToHorizontalBox(Size);
		};
		AddButton(ConfirmButton)->SetPadding(FMargin(0.0f, 0.0f, 9.0f, 0.0f));
		UButton* CancelButton = FMT2UIStyle::MiddleButton(*WidgetTree, NSLOCTEXT("MT2", "RefineCancel", "Cancel"));
		CancelButton->OnClicked.AddUniqueDynamic(this, &UMT2RefinementDialogWidget::HandleCancelClicked);
		AddButton(CancelButton);

		SetIsFocusable(true);
		SetVisibility(ESlateVisibility::Collapsed);
	}
	return Super::RebuildWidget();
}

void UMT2RefinementDialogWidget::OpenRefinement(
	int32 TargetSlot, int32 ScrollSlot, AMT2Npc* Blacksmith)
{
	TakeWidget();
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
	ResultBox->ClearChildren();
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
	if (UHorizontalBoxSlot* CellSlot = ResultBox->AddChildToHorizontalBox(ItemCell(*WidgetTree, FutureTemplate, nullptr)))
	{
		CellSlot->SetPadding(FMargin(0.0f, 0.0f, 3.0f, 0.0f));
		CellSlot->SetVerticalAlignment(VAlign_Center);
	}
	if (UMT2ItemTooltipWidget* Tooltip = UMT2ItemTooltipWidget::Create(GetOwningPlayer(), FutureTemplate, FutureItem.Count, State, -1,
		&FutureItem.GetBonuses(), &FutureItem.GetMetinSockets(), FutureItem.GetSkillVnum()))
	{
		UHorizontalBoxSlot* TooltipSlot = ResultBox->AddChildToHorizontalBox(Tooltip);
		TooltipSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		TooltipSlot->SetVerticalAlignment(VAlign_Top);
	}

	const FMT2RefinementRecipe& Recipe = CurrentTemplate->RefinementRecipe;
	const int64 CurrentYang = State ? State->GetYang() : 0;
	CostText->SetText(
		FText::Format(NSLOCTEXT("MT2", "RefinementYang", "Costs for Advancement: {0} Yang"), FText::FromString(LexToString(Recipe.YangCost))));
	CostText->SetColorAndOpacity(FSlateColor(
		CurrentYang >= Recipe.YangCost ? FMT2UIStyle::ScriptTextColor() : UMT2ItemTooltipWidget::NegativeColor));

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
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
		MaterialsBox->AddChildToVerticalBox(Row)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 2.0f));
		Row->AddChildToHorizontalBox(ItemCell(*WidgetTree, MaterialTemplate, MaterialTemplate
			? UMT2ItemTooltipWidget::Create(GetOwningPlayer(), MaterialTemplate, Material.Count, State) : nullptr))->SetPadding(FMargin(0.0f, 0.0f, 3.0f, 0.0f));
		UOverlay* Line = WidgetTree->ConstructWidget<UOverlay>();
		UHorizontalBoxSlot* LineSlot = Row->AddChildToHorizontalBox(Line);
		LineSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		UOverlaySlot* BackSlot = Line->AddChildToOverlay(WidgetTree->ConstructWidget<UMT2ThinBoard>());
		BackSlot->SetHorizontalAlignment(HAlign_Fill);
		BackSlot->SetVerticalAlignment(VAlign_Fill);
		UTextBlock* Name = FMT2UIStyle::Label(*WidgetTree, FText::FromString(FString::Printf(TEXT("%s x %02d"),
			*MT2ItemUtils::GetDisplayName(MaterialTemplate, Material.GetItemVnum()).ToString(), Material.Count)));
		FSlateFontInfo Outlined = Name->GetFont();
		Outlined.OutlineSettings = FFontOutlineSettings(1, FLinearColor::Black);
		Name->SetFont(Outlined);
		// Missing materials are red.
		Name->SetColorAndOpacity(Owned >= Material.Count ? FLinearColor::FromSRGBColor(FColor(0xDD, 0xDD, 0xDD)) : UMT2ItemTooltipWidget::NegativeColor);
		UOverlaySlot* NameSlot = Line->AddChildToOverlay(Name);
		NameSlot->SetPadding(FMargin(15.0f, 0.0f, 8.0f, 0.0f));
		NameSlot->SetVerticalAlignment(VAlign_Center);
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
