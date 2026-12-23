/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "UI/MT2DragonSoulWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Characters/MT2PlayerCharacter.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/LocalPlayer.h"
#include "Engine/Texture2D.h"
#include "Items/DragonSoul/MT2DragonSoulComponent.h"
#include "Items/MT2ItemUtils.h"
#include "Items/Templates/MT2ItemExtractDragonHeartTemplate.h"
#include "Items/Templates/MT2ItemExtractDragonSoulTemplate.h"
#include "Items/Templates/MT2ItemUseTimeChargeFixedTemplate.h"
#include "Items/Templates/MT2ItemUseTimeChargePercentTemplate.h"
#include "Player/MT2PlayerState.h"
#include "UI/MT2CursorCarrySubsystem.h"
#include "UI/MT2DragonSoulRefineWidget.h"
#include "UI/MT2ItemTooltipWidget.h"
#include "UI/MT2UIStyle.h"

#define LOCTEXT_NAMESPACE "MT2DragonSoul"

namespace
{
	constexpr int32 BagColumns = 8;
	const FLinearColor ExpiredTint(0.35f, 0.35f, 0.35f, 1.0f);
}

UMT2DragonSoulWidget::UMT2DragonSoulWidget(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	Title = LOCTEXT("Title", "Dragon Stone Alchemy");
	BackgroundArt = TEXT("dragon_soul_bg");
	StartPosition = FVector2D(120.0, 0.0);
	TitleWidth = 271.0f;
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

void UMT2DragonSoulWidget::BuildContent()
{
	static const FVector2D SetPositions[] = {{128, 53}, {59, 93}, {59, 179}, {128, 219}, {194, 179}, {194, 93}};
	for (const FVector2D& Position : SetPositions) { AddCell(Position); }
	for (int32 Cell = 0; Cell < UMT2DragonSoulComponent::CellsPerPage; ++Cell)
	{
		AddCell(FVector2D(15.0 + Cell % BagColumns * CellSize, 355.0 + Cell / BagColumns * CellSize));
	}

	SetButtons.Add(AddButton(TEXT("deck1_1"), TEXT("deck1_2"), TEXT("deck1_3"), FVector2D(21.0, 230.0)));
	SetButtons[0]->SetToolTipText(LOCTEXT("Earth", "Earth"));
	SetButtons[0]->OnClicked.AddUniqueDynamic(this, &UMT2DragonSoulWidget::HandleEarth);
	SetButtons.Add(AddButton(TEXT("deck2_1"), TEXT("deck2_2"), TEXT("deck2_3"), FVector2D(234.0, 230.0)));
	SetButtons[1]->SetToolTipText(LOCTEXT("Sky", "Sky"));
	SetButtons[1]->OnClicked.AddUniqueDynamic(this, &UMT2DragonSoulWidget::HandleSky);

	// The tabs are one picture per selected type, with an invisible button over each of them.
	TypeTabs = AddImage(LoadArt(TEXT("tap01")), FVector2D(10.0, 279.0));
	for (int32 Index = 0; Index < FMT2DragonSoulKey::TypeCount; ++Index)
	{
		UButton* Tab = WidgetTree->ConstructWidget<UButton>();
		Tab->IsFocusable = false;
		Tab->SetBackgroundColor(FLinearColor::Transparent);
		FMT2UIStyle::Place(Window, Tab, FVector2D(12.0 + Index * 40.0, 281.0), FVector2D(36.0, 27.0));
		switch (Index)
		{
		case 0: Tab->OnClicked.AddUniqueDynamic(this, &UMT2DragonSoulWidget::HandleType0); break;
		case 1: Tab->OnClicked.AddUniqueDynamic(this, &UMT2DragonSoulWidget::HandleType1); break;
		case 2: Tab->OnClicked.AddUniqueDynamic(this, &UMT2DragonSoulWidget::HandleType2); break;
		case 3: Tab->OnClicked.AddUniqueDynamic(this, &UMT2DragonSoulWidget::HandleType3); break;
		case 4: Tab->OnClicked.AddUniqueDynamic(this, &UMT2DragonSoulWidget::HandleType4); break;
		default: Tab->OnClicked.AddUniqueDynamic(this, &UMT2DragonSoulWidget::HandleType5); break;
		}
	}
	TypeText = AddLabel(FVector2D(18.0, 316.0), FVector2D(250.0, 16.0), ETextJustify::Left);

	const FText GradeNames[] = {LOCTEXT("Rough", "Rough"), LOCTEXT("Cut", "Cut"), LOCTEXT("Rare", "Rare"),
		LOCTEXT("Antique", "Antique"), LOCTEXT("Legendary", "Legendary")};
	for (int32 Index = 0; Index < FMT2DragonSoulKey::GradeCount; ++Index)
	{
		GradeButtons.Add(AddButton(TEXT("s_button01"), TEXT("s_button02"), TEXT("s_button03"),
			FVector2D(16.0 + Index * 51.0, 332.0), GradeNames[Index]));
	}
	GradeButtons[0]->OnClicked.AddUniqueDynamic(this, &UMT2DragonSoulWidget::HandleGrade0);
	GradeButtons[1]->OnClicked.AddUniqueDynamic(this, &UMT2DragonSoulWidget::HandleGrade1);
	GradeButtons[2]->OnClicked.AddUniqueDynamic(this, &UMT2DragonSoulWidget::HandleGrade2);
	GradeButtons[3]->OnClicked.AddUniqueDynamic(this, &UMT2DragonSoulWidget::HandleGrade3);
	GradeButtons[4]->OnClicked.AddUniqueDynamic(this, &UMT2DragonSoulWidget::HandleGrade4);

	ActivateButton = AddButton(TEXT("m_button01"), TEXT("m_button02"), TEXT("m_button03"), FVector2D(217.0, 492.0), LOCTEXT("Activate", "Activate"));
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
	for (int32 Cell = 0; Cell < GetCellCount(); ++Cell)
	{
		const FMT2ItemSlot Stone = Stones->GetStone(GetStoneSlot(Cell));
		SetCell(Cell, Stone.IsEmpty() ? nullptr : LoadStoneIcon(this, Stone.Vnum),
			Stone.IsEmpty() ? nullptr : MakeStoneTooltip(*this, Stone),
			Stone.RemainingWearSeconds > 0.0 ? FLinearColor::White : ExpiredTint);
	}
	for (int32 Index = 0; Index < SetButtons.Num(); ++Index)
	{
		const FString Art = FString::Printf(TEXT("deck%d_"), Index + 1);
		SetButtonArt(SetButtons[Index], Art + (Index == Set ? TEXT("3") : TEXT("1")), Art + (Index == Set ? TEXT("3") : TEXT("2")), Art + TEXT("3"));
	}
	for (int32 Index = 0; Index < GradeButtons.Num(); ++Index)
	{
		SetButtonArt(GradeButtons[Index], Index == Grade ? TEXT("s_button03") : TEXT("s_button01"),
			Index == Grade ? TEXT("s_button03") : TEXT("s_button02"), TEXT("s_button03"));
	}
	const bool bActive = Stones->GetActiveSet() == Set;
	SetButtonArt(ActivateButton, bActive ? TEXT("m_button03") : TEXT("m_button01"), bActive ? TEXT("m_button03") : TEXT("m_button02"), TEXT("m_button03"));

	const FText TypeNames[] = {LOCTEXT("Diamond", "Dragon Diamond"), LOCTEXT("Ruby", "Dragon Ruby"), LOCTEXT("Jade", "Dragon Jade"),
		LOCTEXT("Sapphire", "Dragon Sapphire"), LOCTEXT("Garnet", "Dragon Garnet"), LOCTEXT("Onyx", "Dragon Onyx")};
	TypeText->SetText(TypeNames[Type]);
	TypeTabs->SetBrush(FMT2UIStyle::TextureBrush(LoadArt(FString::Printf(TEXT("tap%02d"), Type + 1))));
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
	Ask(LOCTEXT("EquipWarning", "It is difficult to remove a Dragon Stone once it is attached. Would you still like to continue?"),
		[this, BagSlot, SetSlot]() { if (auto* Stones = GetStones(*this)) { Stones->ServerEquipStone(BagSlot, SetSlot); } });
}

void UMT2DragonSoulWidget::AskRemove(int32 SetSlot, int32 BagSlot, int32 ExtractorSlot)
{
	Ask(LOCTEXT("RemoveWarning", "The Dragon Stone may be destroyed in the process. Would you still like to continue?"),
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
	else if (Carry.GetCarryKind() == EMT2CarryKind::InventoryItem && Carry.GetSourceQuickSlot() == INDEX_NONE && Stones->FindStone(StoneSlot))
	{
		const UMT2ItemTemplate* Item = MT2ItemUtils::ResolveTemplate(this, Carry.GetCarryVnum());
		if (Cast<UMT2ItemExtractDragonSoulTemplate>(Item) && bTargetInSet) { AskRemove(StoneSlot, INDEX_NONE, Source); }
		else if (Cast<UMT2ItemExtractDragonHeartTemplate>(Item) && !bTargetInSet)
		{
			Ask(LOCTEXT("HeartWarning", "The Dragon Stone will be destroyed to extract its heart. Would you still like to continue?"),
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
