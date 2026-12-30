/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "UI/MT2DragonSoulWidget.h"

#include "Characters/MT2PlayerCharacter.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/WidgetSwitcher.h"
#include "Engine/LocalPlayer.h"
#include "Engine/Texture2D.h"
#include "Items/DragonSoul/MT2DragonSoulComponent.h"
#include "Items/MT2ItemUtils.h"
#include "Items/Templates/MT2ItemExtractDragonHeartTemplate.h"
#include "Items/Templates/MT2ItemExtractDragonSoulTemplate.h"
#include "Items/Templates/MT2ItemUseTimeChargeFixedTemplate.h"
#include "Items/Templates/MT2ItemUseTimeChargePercentTemplate.h"
#include "Player/MT2PlayerState.h"
#include "Storage/MT2StorageComponent.h"
#include "UI/MT2CursorCarrySubsystem.h"
#include "UI/MT2DragonSoulRefineWidget.h"
#include "UI/MT2ItemTooltipWidget.h"
#include "UI/MT2QuestionWidget.h"
#include "UI/MT2UIStyle.h"

#define LOCTEXT_NAMESPACE "MT2DragonSoul"

UMT2DragonSoulWidget::UMT2DragonSoulWidget(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	TypeNames = {LOCTEXT("Diamond", "Dragon Diamond"), LOCTEXT("Ruby", "Dragon Ruby"), LOCTEXT("Jade", "Dragon Jade"),
		LOCTEXT("Sapphire", "Dragon Sapphire"), LOCTEXT("Garnet", "Dragon Garnet"), LOCTEXT("Onyx", "Dragon Onyx")};
}

UMT2DragonSoulComponent* UMT2DragonSoulWidget::GetStones(const UUserWidget& Widget)
{
	const auto* Player = Cast<AMT2PlayerCharacter>(Widget.GetOwningPlayerPawn());
	return Player ? Player->GetDragonSoulComponent() : nullptr;
}

UTexture2D* UMT2DragonSoulWidget::LoadStoneIcon(const UObject* Context, int32 Vnum)
{
	const UMT2ItemTemplate* Template = MT2ItemUtils::ResolveTemplate(Context, Vnum);
	return Template ? Template->Icon.LoadSynchronous() : nullptr;
}

UWidget* UMT2DragonSoulWidget::MakeStoneTooltip(const UUserWidget& Widget, const FMT2ItemSlot& Stone)
{
	APlayerController* Controller = Widget.GetOwningPlayer();
	const auto* Viewer = Controller ? Controller->GetPlayerState<AMT2PlayerState>() : nullptr;
	const UMT2ItemTemplate* Template = MT2ItemUtils::ResolveTemplate(&Widget, Stone.Vnum);
	return Viewer && Template ? UMT2ItemTooltipWidget::Create(Controller, Template, 1, Viewer, -1, &Stone.GetBonuses(),
		nullptr, 0, INDEX_NONE, nullptr, &Stone, Stone.Vnum) : nullptr;
}

int32 UMT2DragonSoulWidget::GetSlotCount() const
{
	return UMT2DragonSoulComponent::SlotsPerSet + UMT2DragonSoulComponent::CellsPerPage;
}

void UMT2DragonSoulWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetButtons = {EarthButton, SkyButton};
	GradeButtons = {GradeButton0, GradeButton1, GradeButton2, GradeButton3, GradeButton4};
	EarthButton->OnClicked.AddUniqueDynamic(this, &UMT2DragonSoulWidget::HandleEarth);
	SkyButton->OnClicked.AddUniqueDynamic(this, &UMT2DragonSoulWidget::HandleSky);
	TypeButton0->OnClicked.AddUniqueDynamic(this, &UMT2DragonSoulWidget::HandleType0);
	TypeButton1->OnClicked.AddUniqueDynamic(this, &UMT2DragonSoulWidget::HandleType1);
	TypeButton2->OnClicked.AddUniqueDynamic(this, &UMT2DragonSoulWidget::HandleType2);
	TypeButton3->OnClicked.AddUniqueDynamic(this, &UMT2DragonSoulWidget::HandleType3);
	TypeButton4->OnClicked.AddUniqueDynamic(this, &UMT2DragonSoulWidget::HandleType4);
	TypeButton5->OnClicked.AddUniqueDynamic(this, &UMT2DragonSoulWidget::HandleType5);
	GradeButton0->OnClicked.AddUniqueDynamic(this, &UMT2DragonSoulWidget::HandleGrade0);
	GradeButton1->OnClicked.AddUniqueDynamic(this, &UMT2DragonSoulWidget::HandleGrade1);
	GradeButton2->OnClicked.AddUniqueDynamic(this, &UMT2DragonSoulWidget::HandleGrade2);
	GradeButton3->OnClicked.AddUniqueDynamic(this, &UMT2DragonSoulWidget::HandleGrade3);
	GradeButton4->OnClicked.AddUniqueDynamic(this, &UMT2DragonSoulWidget::HandleGrade4);
	ActivateButton->OnClicked.AddUniqueDynamic(this, &UMT2DragonSoulWidget::HandleActivate);
}

void UMT2DragonSoulWidget::Open()
{
	Super::Open();
	if (UMT2DragonSoulComponent* Stones = GetStones(*this))
	{
		Stones->OnDragonSoulsChanged.AddUniqueDynamic(this, &UMT2DragonSoulWidget::Refresh);
		if (Stones->GetActiveSet() != INDEX_NONE) { Set = Stones->GetActiveSet(); }
	}
	Refresh();
}

int32 UMT2DragonSoulWidget::GetStoneSlot(int32 Cell) const
{
	return Cell < UMT2DragonSoulComponent::SlotsPerSet ? UMT2DragonSoulComponent::GetSetSlot(Set, Cell)
		: UMT2DragonSoulComponent::GetPageSlot(Type, Grade) + Cell - UMT2DragonSoulComponent::SlotsPerSet;
}

void UMT2DragonSoulWidget::Refresh()
{
	const UMT2DragonSoulComponent* Stones = GetStones(*this);
	if (!IsOpen() || !Stones) { return; }
	for (int32 Cell = 0; Cell < GetSlotCount(); ++Cell)
	{
		const FMT2ItemSlot Stone = Stones->GetStone(GetStoneSlot(Cell));
		SetCell(Cell, Stone.IsEmpty() ? nullptr : LoadStoneIcon(this, Stone.Vnum),
			Stone.IsEmpty() ? nullptr : MakeStoneTooltip(*this, Stone),
			Stone.RemainingWearSeconds > 0.0 ? FLinearColor::White : ExpiredTint);
	}
	for (int32 Index = 0; Index < SetButtons.Num(); ++Index) { HoldButton(SetButtons[Index], Index == Set); }
	for (int32 Index = 0; Index < GradeButtons.Num(); ++Index) { HoldButton(GradeButtons[Index], Index == Grade); }
	HoldButton(ActivateButton, Stones->GetActiveSet() == Set);
	TypeText->SetText(TypeNames.IsValidIndex(Type) ? TypeNames[Type] : FText::GetEmpty());
	TypeTabs->SetActiveWidgetIndex(Type);
}

void UMT2DragonSoulWidget::ShowSet(int32 NewSet)
{
	UMT2DragonSoulComponent* Stones = GetStones(*this);
	// As in the original, only the set on display can be active.
	if (Stones && NewSet != Set && Stones->GetActiveSet() != INDEX_NONE) { Stones->ServerDeactivateSets(); }
	Set = NewSet;
	Refresh();
}

void UMT2DragonSoulWidget::ShowPage(int32 NewType, int32 NewGrade)
{
	Type = NewType;
	Grade = NewGrade;
	Refresh();
}

void UMT2DragonSoulWidget::HandleActivate()
{
	UMT2DragonSoulComponent* Stones = GetStones(*this);
	if (!Stones) { return; }
	if (Stones->GetActiveSet() == Set) { Stones->ServerDeactivateSets(); }
	else { Stones->ServerActivateSet(Set); }
}

void UMT2DragonSoulWidget::AskEquip(int32 BagSlot, int32 SetSlot)
{
	QuestionWidget->Ask(LOCTEXT("EquipWarning", "It is difficult to remove a Dragon Stone once it is attached. Would you still like to continue?"),
		[this, BagSlot, SetSlot]() { if (auto* Stones = GetStones(*this)) { Stones->ServerEquipStone(BagSlot, SetSlot); } });
}

void UMT2DragonSoulWidget::AskRemove(int32 SetSlot, int32 BagSlot, int32 ExtractorSlot)
{
	QuestionWidget->Ask(LOCTEXT("RemoveWarning", "The Dragon Stone may be destroyed in the process. Would you still like to continue?"),
		[this, SetSlot, BagSlot, ExtractorSlot]() { if (auto* Stones = GetStones(*this)) { Stones->ServerRemoveStone(SetSlot, BagSlot, ExtractorSlot); } });
}

void UMT2DragonSoulWidget::PlaceCarried(UMT2CursorCarrySubsystem& Carry, int32 StoneSlot)
{
	UMT2DragonSoulComponent* Stones = GetStones(*this);
	const int32 Source = Carry.GetCarryPayload();
	const bool bTargetInSet = UMT2DragonSoulComponent::IsSetSlot(StoneSlot);
	if (Carry.GetCarryKind() == EMT2CarryKind::DragonSoul)
	{
		const bool bSourceInSet = UMT2DragonSoulComponent::IsSetSlot(Source);
		if (!bSourceInSet && bTargetInSet) { AskEquip(Source, StoneSlot); }
		else if (bSourceInSet && !bTargetInSet) { AskRemove(Source, StoneSlot, INDEX_NONE); }
		else if (!bSourceInSet && Source != StoneSlot) { Stones->ServerMoveStone(Source, StoneSlot); }
	}
	else if (Carry.GetCarryKind() == EMT2CarryKind::Storage && !bTargetInSet)
	{
		Cast<AMT2PlayerCharacter>(Stones->GetOwner())->GetStorageComponent()->ServerWithdraw(Source, StoneSlot);
	}
	else if (Carry.GetCarryKind() == EMT2CarryKind::InventoryItem && Carry.GetSourceQuickSlot() == INDEX_NONE && Stones->FindStone(StoneSlot))
	{
		const UMT2ItemTemplate* Item = MT2ItemUtils::ResolveTemplate(this, Carry.GetCarryVnum());
		if (Cast<UMT2ItemExtractDragonSoulTemplate>(Item) && bTargetInSet) { AskRemove(StoneSlot, INDEX_NONE, Source); }
		else if (Cast<UMT2ItemExtractDragonHeartTemplate>(Item) && !bTargetInSet)
		{
			QuestionWidget->Ask(LOCTEXT("HeartWarning", "The Dragon Stone will be destroyed to extract its heart. Would you still like to continue?"),
				[this, StoneSlot, Source]() { if (auto* Owned = GetStones(*this)) { Owned->ServerUseItemOnStone(StoneSlot, Source); } });
		}
		else if (Cast<UMT2ItemUseTimeChargeFixedTemplate>(Item) || Cast<UMT2ItemUseTimeChargePercentTemplate>(Item))
		{
			Stones->ServerUseItemOnStone(StoneSlot, Source);
		}
	}
	Carry.EndCarry();
}

void UMT2DragonSoulWidget::HandleCellClicked(int32 Cell, bool bRightButton)
{
	UMT2DragonSoulComponent* Stones = GetStones(*this);
	UMT2CursorCarrySubsystem* Carry = GetOwningLocalPlayer() ? GetOwningLocalPlayer()->GetSubsystem<UMT2CursorCarrySubsystem>() : nullptr;
	if (!Stones || !Carry) { return; }
	const int32 StoneSlot = GetStoneSlot(Cell);
	const FMT2ItemSlot* Stone = Stones->FindStone(StoneSlot);
	const bool bInSet = UMT2DragonSoulComponent::IsSetSlot(StoneSlot);
	if (bRightButton)
	{
		if (!Stone) { return; }
		if (bInSet) { AskRemove(StoneSlot, INDEX_NONE, INDEX_NONE); }
		else if (RefineWidget.IsValid() && RefineWidget->IsOpen()) { RefineWidget->AddStone(StoneSlot); }
		else { AskEquip(StoneSlot, UMT2DragonSoulComponent::GetSetSlot(Set, FMT2DragonSoulKey::FromVnum(Stone->Vnum).Type)); }
	}
	else if (Carry->IsCarrying()) { PlaceCarried(*Carry, StoneSlot); }
	else if (Stone)
	{
		UTexture2D* Icon = LoadStoneIcon(this, Stone->Vnum);
		Carry->BeginCarry(EMT2CarryKind::DragonSoul, Stone->Vnum, StoneSlot, Icon ? FMT2UIStyle::TextureBrush(Icon) : FSlateBrush());
	}
}

#undef LOCTEXT_NAMESPACE
