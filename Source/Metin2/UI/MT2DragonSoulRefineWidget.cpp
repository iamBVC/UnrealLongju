/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "UI/MT2DragonSoulRefineWidget.h"

#include "Characters/MT2PlayerCharacter.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Engine/LocalPlayer.h"
#include "Engine/Texture2D.h"
#include "Items/DragonSoul/MT2DragonSoulComponent.h"
#include "Items/DragonSoul/MT2DragonSoulSettings.h"
#include "Items/MT2InventoryComponent.h"
#include "Items/Templates/MT2ItemMaterialDragonSoulRefineBlessedTemplate.h"
#include "Items/Templates/MT2ItemMaterialDragonSoulRefineHolyTemplate.h"
#include "Items/Templates/MT2ItemMaterialDragonSoulRefineNormalTemplate.h"
#include "Player/MT2PlayerController.h"
#include "UI/MT2CursorCarrySubsystem.h"
#include "UI/MT2DragonSoulWidget.h"

#define LOCTEXT_NAMESPACE "MT2DragonSoulRefine"

namespace
{
	constexpr int32 InputColumns = 5;
	// Strength recipe: the bean comes first.
	constexpr int32 BeanCell = 0;
	const FLinearColor MissingTint(1.0f, 1.0f, 1.0f, 0.35f);

	const FMT2DragonSoulStrengthRules* FindBeanRules(const UMT2ItemTemplate* Item)
	{
		const UMT2DragonSoulSettings& Settings = UMT2DragonSoulSettings::Get();
		return Cast<UMT2ItemMaterialDragonSoulRefineNormalTemplate>(Item) ? &Settings.NormalBean
			: Cast<UMT2ItemMaterialDragonSoulRefineBlessedTemplate>(Item) ? &Settings.BlessedBean
			: Cast<UMT2ItemMaterialDragonSoulRefineHolyTemplate>(Item) ? &Settings.HolyBean : nullptr;
	}

	const UMT2InventoryComponent* GetInventory(const UUserWidget& Widget)
	{
		const auto* Player = Cast<AMT2PlayerCharacter>(Widget.GetOwningPlayerPawn());
		return Player ? Player->GetInventoryComponent() : nullptr;
	}
}

UMT2DragonSoulRefineWidget::UMT2DragonSoulRefineWidget(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	Title = LOCTEXT("Title", "Refinement Window");
	BackgroundArt = TEXT("dragon_soul_refine_bg");
	StartPosition = FVector2D(-190.0, 0.0);
	TitlePosition = FVector2D(5.0, 7.0);
	TitleWidth = 275.0f;
	TitleTextOffset = 1.0f;
}

void UMT2DragonSoulRefineWidget::BuildContent()
{
	for (int32 Cell = 0; Cell < UMT2DragonSoulComponent::RefineSlotCount; ++Cell)
	{
		AddCell(FVector2D(15.0 + Cell % InputColumns * CellSize, 39.0 + Cell / InputColumns * CellSize));
	}
	AddCell(FVector2D(207.0, 39.0)); // The original shows up to 2x3 results, but there is never more than one.

	const FText Names[] = {LOCTEXT("Class", "Class"), LOCTEXT("Clarity", "Clarity grade"), LOCTEXT("Level", "Level")};
	const double Positions[] = {36.0, 118.0, 198.0};
	for (int32 Index = 0; Index < 3; ++Index)
	{
		KindButtons.Add(AddButton(TEXT("button_01"), TEXT("button_02"), TEXT("button_03"), FVector2D(Positions[Index], 148.0), Names[Index]));
	}
	KindButtons[0]->OnClicked.AddUniqueDynamic(this, &UMT2DragonSoulRefineWidget::HandleGrade);
	KindButtons[1]->OnClicked.AddUniqueDynamic(this, &UMT2DragonSoulRefineWidget::HandleStep);
	KindButtons[2]->OnClicked.AddUniqueDynamic(this, &UMT2DragonSoulRefineWidget::HandleStrength);
	FeeText = AddLabel(FVector2D(102.0, 181.0), FVector2D(150.0, 16.0), ETextJustify::Right);
	RefineButton = AddButton(TEXT("l_button01"), TEXT("l_button02"), TEXT("l_button03"), FVector2D(188.0, 200.0), LOCTEXT("Refine", "Refine"));
	RefineButton->OnClicked.AddUniqueDynamic(this, &UMT2DragonSoulRefineWidget::HandleRefine);
}

void UMT2DragonSoulRefineWidget::OpenFor(AActor* InNpc)
{
	Npc = InNpc;
	Open();
	UMT2DragonSoulComponent* Component = UMT2DragonSoulWidget::GetStones(*this);
	if (Component && BoundStones != Component)
	{
		BoundStones = Component;
		Component->OnDragonSoulsChanged.AddUniqueDynamic(this, &UMT2DragonSoulRefineWidget::HandleStonesChanged);
		Component->OnRefinementFinished.AddUObject(this, &UMT2DragonSoulRefineWidget::HandleFinished);
	}
	SetKind(EMT2DragonSoulRefineKind::Grade);
}

void UMT2DragonSoulRefineWidget::Close()
{
	if (IsOpen() && BoundStones.IsValid()) { BoundStones->ServerCloseRefinement(); }
	Super::Close();
}

void UMT2DragonSoulRefineWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	const APawn* Player = GetOwningPlayerPawn();
	if (IsOpen() && (!Npc.IsValid() || !Player || FVector::Dist(Npc->GetActorLocation(), Player->GetActorLocation()) >
		UMT2DragonSoulSettings::Get().RefineDistance)) { Close(); }
}

bool UMT2DragonSoulRefineWidget::Say(const FText& Message) const
{
	if (auto* Controller = Cast<AMT2PlayerController>(GetOwningPlayer())) { Controller->AddInfoChatLine(Message.ToString()); }
	return false;
}

int32 UMT2DragonSoulRefineWidget::GetRequirements(const FMT2DragonSoulKey& Key, int32& OutFee) const
{
	const UMT2DragonSoulSettings& Settings = UMT2DragonSoulSettings::Get();
	OutFee = 0;
	if (Kind == EMT2DragonSoulRefineKind::Strength)
	{
		FMT2DragonSoulKey Next = Key;
		++Next.Strength;
		return Settings.GetPowerPercent(Next) > 0.0f ? 1 : 0;
	}
	const FMT2DragonSoulCombineRules* Rules = Kind == EMT2DragonSoulRefineKind::Grade
		? (Settings.Grades.IsValidIndex(Key.Grade) ? &Settings.Grades[Key.Grade].Combine : nullptr)
		: (Settings.StepCombine.IsValidIndex(Key.Step) ? &Settings.StepCombine[Key.Step] : nullptr);
	OutFee = Rules ? Rules->Fee : 0;
	return Rules ? Rules->RequiredStones : 0;
}

void UMT2DragonSoulRefineWidget::SetKind(EMT2DragonSoulRefineKind NewKind)
{
	Kind = NewKind;
	Stones.Reset();
	BeanSlot = ResultSlot = INDEX_NONE;
	Refresh();
}

void UMT2DragonSoulRefineWidget::AddStone(int32 BagSlot)
{
	const FMT2ItemSlot* Stone = BoundStones.IsValid() && UMT2DragonSoulComponent::IsBagSlot(BagSlot) ? BoundStones->FindStone(BagSlot) : nullptr;
	if (!Stone || Stones.Contains(BagSlot)) { return; }
	const FMT2DragonSoulKey Key = FMT2DragonSoulKey::FromVnum(Stone->Vnum);
	int32 Fee = 0;
	const int32 Required = GetRequirements(Key, Fee);
	if (Required <= 0)
	{
		Say(Kind == EMT2DragonSoulRefineKind::Strength ? LOCTEXT("Highest", "This Dragon Stone has already reached the highest level.")
			: LOCTEXT("CannotRefine", "This Dragon Stone cannot be refined."));
		return;
	}
	if (const FMT2ItemSlot* First = Stones.IsEmpty() ? nullptr : BoundStones->FindStone(Stones[0]))
	{
		const FMT2DragonSoulKey Other = FMT2DragonSoulKey::FromVnum(First->Vnum);
		if (Other.Type != Key.Type || Other.Grade != Key.Grade || (Kind != EMT2DragonSoulRefineKind::Grade && Other.Step != Key.Step))
		{
			Say(LOCTEXT("WrongStone", "That is the wrong Dragon Stone."));
			return;
		}
	}
	if (Stones.Num() >= Required) { return; }
	Stones.Add(BagSlot);
	ResultSlot = INDEX_NONE;
	Refresh();
}

bool UMT2DragonSoulRefineWidget::AddBean(int32 InventorySlot)
{
	const UMT2InventoryComponent* Inventory = GetInventory(*this);
	if (!Inventory || !FindBeanRules(Inventory->GetTemplateAtSlot(InventorySlot))) { return false; }
	if (Kind != EMT2DragonSoulRefineKind::Strength) { SetKind(EMT2DragonSoulRefineKind::Strength); }
	BeanSlot = InventorySlot;
	ResultSlot = INDEX_NONE;
	Refresh();
	return true;
}

void UMT2DragonSoulRefineWidget::HandleStonesChanged()
{
	if (!IsOpen() || !BoundStones.IsValid()) { return; }
	Stones.RemoveAll([this](int32 BagSlot) { return !BoundStones->FindStone(BagSlot); });
	Refresh();
}

void UMT2DragonSoulRefineWidget::HandleFinished(int32 InResultSlot)
{
	Stones.Reset();
	ResultSlot = InResultSlot;
	Refresh();
}

void UMT2DragonSoulRefineWidget::Refresh()
{
	const UMT2InventoryComponent* Inventory = GetInventory(*this);
	if (!IsOpen() || !BoundStones.IsValid() || !Inventory) { return; }
	const bool bStrength = Kind == EMT2DragonSoulRefineKind::Strength;
	const FMT2DragonSoulStrengthRules* Bean = bStrength ? FindBeanRules(Inventory->GetTemplateAtSlot(BeanSlot)) : nullptr;
	if (!Bean) { BeanSlot = INDEX_NONE; }
	const FMT2ItemSlot* First = Stones.IsEmpty() ? nullptr : BoundStones->FindStone(Stones[0]);
	int32 Fee = 0;
	const int32 Required = First ? GetRequirements(FMT2DragonSoulKey::FromVnum(First->Vnum), Fee) : 1;
	if (Bean) { Fee = Bean->Fee; }

	const int32 FirstStoneCell = bStrength ? BeanCell + 1 : 0;
	for (int32 Cell = 0; Cell < UMT2DragonSoulComponent::RefineSlotCount; ++Cell)
	{
		const int32 Index = Cell - FirstStoneCell;
		if (Index < 0)
		{
			SetCell(Cell, Bean ? Inventory->GetTemplateAtSlot(BeanSlot)->Icon.LoadSynchronous() : nullptr);
		}
		else if (Stones.IsValidIndex(Index) && BoundStones->FindStone(Stones[Index]))
		{
			const FMT2ItemSlot Stone = BoundStones->GetStone(Stones[Index]);
			SetCell(Cell, UMT2DragonSoulWidget::LoadStoneIcon(this, Stone.Vnum), UMT2DragonSoulWidget::MakeStoneTooltip(*this, Stone));
		}
		else if (Index < Required) { SetCell(Cell, First ? UMT2DragonSoulWidget::LoadStoneIcon(this, First->Vnum) : nullptr, nullptr, MissingTint); }
		else { SetCell(Cell, LoadArt(TEXT("cap"))); }
	}
	// The stone can arrive after the message that announces it.
	const FMT2ItemSlot Result = BoundStones->GetStone(ResultSlot);
	SetCell(UMT2DragonSoulComponent::RefineSlotCount, Result.IsEmpty() ? nullptr : UMT2DragonSoulWidget::LoadStoneIcon(this, Result.Vnum),
		Result.IsEmpty() ? nullptr : UMT2DragonSoulWidget::MakeStoneTooltip(*this, Result));

	FeeText->SetText(FText::Format(LOCTEXT("Fee", "{0} Yang"), FText::AsNumber(Fee)));
	RefineButton->SetIsEnabled(First && Stones.Num() == Required && (!bStrength || Bean));
	for (int32 Index = 0; Index < KindButtons.Num(); ++Index)
	{
		const bool bSelected = Index == static_cast<int32>(Kind);
		SetButtonArt(KindButtons[Index], bSelected ? TEXT("button_03") : TEXT("button_01"),
			bSelected ? TEXT("button_03") : TEXT("button_02"), TEXT("button_03"));
	}
}

void UMT2DragonSoulRefineWidget::HandleRefine()
{
	if (BoundStones.IsValid() && !Stones.IsEmpty()) { BoundStones->ServerRefine(Kind, Stones, BeanSlot); }
}

void UMT2DragonSoulRefineWidget::HandleCellClicked(int32 Cell, bool bRightButton)
{
	UMT2CursorCarrySubsystem* Carry = GetOwningLocalPlayer() ? GetOwningLocalPlayer()->GetSubsystem<UMT2CursorCarrySubsystem>() : nullptr;
	if (!Carry) { return; }
	if (!bRightButton && Carry->IsCarrying())
	{
		if (Carry->GetCarryKind() == EMT2CarryKind::DragonSoul)
		{
			if (UMT2DragonSoulComponent::IsBagSlot(Carry->GetCarryPayload())) { AddStone(Carry->GetCarryPayload()); }
			else { Say(LOCTEXT("InSet", "Take the Dragon Stone out of its set first.")); }
		}
		else if (Carry->GetCarryKind() != EMT2CarryKind::InventoryItem || !AddBean(Carry->GetCarryPayload()))
		{
			Say(LOCTEXT("NotAStone", "That is not a Dragon Stone."));
		}
		Carry->EndCarry();
		return;
	}
	// Any other click takes the piece back out.
	const bool bStrength = Kind == EMT2DragonSoulRefineKind::Strength;
	const int32 Index = Cell - (bStrength ? BeanCell + 1 : 0);
	if (bStrength && Cell == BeanCell) { BeanSlot = INDEX_NONE; }
	else if (Stones.IsValidIndex(Index)) { Stones.RemoveAt(Index); }
	else { return; }
	Refresh();
}

#undef LOCTEXT_NAMESPACE
