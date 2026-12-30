/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "UI/MT2StorageWidget.h"

#include "Characters/MT2PlayerCharacter.h"
#include "Components/Button.h"
#include "Components/EditableTextBox.h"
#include "Engine/LocalPlayer.h"
#include "Engine/Texture2D.h"
#include "Items/DragonSoul/MT2DragonSoulComponent.h"
#include "Items/MT2ItemUtils.h"
#include "Player/MT2PlayerState.h"
#include "Storage/MT2StorageComponent.h"
#include "UI/MT2CursorCarrySubsystem.h"
#include "UI/MT2ItemTooltipWidget.h"
#include "UI/MT2QuestionWidget.h"
#include "UI/MT2UIStyle.h"

#define LOCTEXT_NAMESPACE "MT2Storage"

namespace
{
	UMT2StorageComponent* GetStorage(const UUserWidget& Widget)
	{
		const auto* Player = Cast<AMT2PlayerCharacter>(Widget.GetOwningPlayerPawn());
		return Player ? Player->GetStorageComponent() : nullptr;
	}
}

int32 UMT2StorageWidget::GetSlotColumns() const
{
	return UMT2StorageComponent::Columns;
}

int32 UMT2StorageWidget::GetSlotCount() const
{
	return UMT2StorageComponent::CellsPerPage;
}

void UMT2StorageWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	PageButtons = {FirstPageButton, SecondPageButton, ThirdPageButton};
	FirstPageButton->OnClicked.AddUniqueDynamic(this, &UMT2StorageWidget::HandleFirstPage);
	SecondPageButton->OnClicked.AddUniqueDynamic(this, &UMT2StorageWidget::HandleSecondPage);
	ThirdPageButton->OnClicked.AddUniqueDynamic(this, &UMT2StorageWidget::HandleThirdPage);
	ChangePasswordButton->OnClicked.AddUniqueDynamic(this, &UMT2StorageWidget::HandleChangePassword);
	CloseButton->OnClicked.AddUniqueDynamic(this, &UMT2StorageWidget::HandleCloseStorage);
}

void UMT2StorageWidget::ShowView()
{
	const UMT2StorageComponent* Storage = GetStorage(*this);
	if (!Storage || !Storage->IsOpen())
	{
		auto* Carry = GetOwningLocalPlayer() ? GetOwningLocalPlayer()->GetSubsystem<UMT2CursorCarrySubsystem>() : nullptr;
		if (Carry && Carry->GetCarryKind() == EMT2CarryKind::Storage) { Carry->EndCarry(); }
		Super::Close();
		return;
	}
	if (!IsOpen())
	{
		Open();
		const int32 Pages = Storage->GetView().Pages;
		for (int32 Index = 0; Index < PageButtons.Num(); ++Index)
		{
			PageButtons[Index]->SetVisibility(Index < Pages ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		}
		SelectPage(0);
		return;
	}
	Refresh();
}

void UMT2StorageWidget::SelectPage(int32 NewPage)
{
	Page = NewPage;
	for (int32 Index = 0; Index < PageButtons.Num(); ++Index) { HoldButton(PageButtons[Index], Index == Page); }
	Refresh();
}

void UMT2StorageWidget::Close()
{
	if (UMT2StorageComponent* Storage = GetStorage(*this); Storage && Storage->IsOpen()) { Storage->ServerClose(); }
	else { Super::Close(); }
}

void UMT2StorageWidget::HandleChangePassword()
{
	if (UMT2StorageComponent* Storage = GetStorage(*this)) { Storage->ShowChangePassword(); }
}

void UMT2StorageWidget::Refresh()
{
	const UMT2StorageComponent* Storage = GetStorage(*this);
	if (!Storage) { return; }
	for (int32 Cell = 0; Cell < GetSlotCount(); ++Cell) { SetCell(Cell, nullptr); }
	const auto* Viewer = GetOwningPlayer() ? GetOwningPlayer()->GetPlayerState<AMT2PlayerState>() : nullptr;
	for (const FMT2StoredItem& Entry : Storage->GetView().Items)
	{
		const FMT2ItemSlot& Item = Entry.Item;
		const int32 Cell = Entry.Cell - Page * UMT2StorageComponent::CellsPerPage;
		const UMT2ItemTemplate* Template = MT2ItemUtils::ResolveTemplate(this, Item.Vnum);
		if (!Template || Cell < 0 || Cell >= GetSlotCount()) { continue; }
		SetCell(Cell, Template->Icon.LoadSynchronous(), Viewer ? UMT2ItemTooltipWidget::Create(GetOwningPlayer(), Template,
			Item.Count, Viewer, 0, &Item.GetBonuses(), &Item.GetMetinSockets(), Item.GetSkillVnum(),
			Item.GetAutoRecoveryState().RemainingAmount, &Item.GetAccessorySockets(), &Item, Item.Vnum) : nullptr,
			FLinearColor::White, Item.Count, MT2ItemUtils::GetInventorySize(this, Item.Vnum));
	}
}

void UMT2StorageWidget::HandleCellClicked(int32 Cell, bool bRightButton)
{
	UMT2StorageComponent* Storage = GetStorage(*this);
	auto* Carry = GetOwningLocalPlayer() ? GetOwningLocalPlayer()->GetSubsystem<UMT2CursorCarrySubsystem>() : nullptr;
	if (!Storage || !Carry) { return; }
	const int32 StorageCell = Page * UMT2StorageComponent::CellsPerPage + Cell;
	if (bRightButton) { Carry->EndCarry(); return; }
	if (Carry->IsCarrying())
	{
		const int32 Source = Carry->GetCarryPayload();
		if (Carry->GetCarryKind() == EMT2CarryKind::Storage) { Storage->ServerMove(Source, StorageCell); }
		else if (Carry->GetSourceQuickSlot() == INDEX_NONE && (Carry->GetCarryKind() == EMT2CarryKind::InventoryItem ||
			(Carry->GetCarryKind() == EMT2CarryKind::DragonSoul && UMT2DragonSoulComponent::IsBagSlot(Source))))
		{
			Storage->ServerDeposit(Source, StorageCell);
		}
		Carry->EndCarry();
		return;
	}
	if (const FMT2StoredItem* Entry = UMT2StorageComponent::FindItemAt(this, Storage->GetView().Items, StorageCell))
	{
		const UMT2ItemTemplate* Template = MT2ItemUtils::ResolveTemplate(this, Entry->Item.Vnum);
		UTexture2D* Icon = Template ? Template->Icon.LoadSynchronous() : nullptr;
		Carry->BeginCarry(EMT2CarryKind::Storage, Entry->Item.Vnum, Entry->Cell, Icon ? FMT2UIStyle::TextureBrush(Icon) : FSlateBrush());
	}
}

void UMT2StoragePasswordWindow::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	for (UEditableTextBox* Input : GetInputs())
	{
		Input->OnTextChanged.AddUniqueDynamic(this, &UMT2StoragePasswordWindow::HandleTextChanged);
		Input->OnTextCommitted.AddUniqueDynamic(this, &UMT2StoragePasswordWindow::HandleCommitted);
	}
	OkButton->OnClicked.AddUniqueDynamic(this, &UMT2StoragePasswordWindow::HandleOk);
	CancelButton->OnClicked.AddUniqueDynamic(this, &UMT2StoragePasswordWindow::HandleCancel);
}

void UMT2StoragePasswordWindow::HandleTextChanged(const FText& Text)
{
	for (UEditableTextBox* Input : GetInputs())
	{
		const FString Typed = Input->GetText().ToString();
		if (Typed.Len() > UMT2StorageComponent::MaxPasswordLength)
		{
			Input->SetText(FText::FromString(Typed.Left(UMT2StorageComponent::MaxPasswordLength)));
		}
	}
}

void UMT2StoragePasswordWindow::HandleCommitted(const FText& Text, ETextCommit::Type CommitMethod)
{
	if (CommitMethod == ETextCommit::OnEnter && IsOpen()) { Accept(); }
}

void UMT2StoragePasswordWindow::ClearInputs()
{
	for (UEditableTextBox* Input : GetInputs()) { Input->SetText(FText::GetEmpty()); }
}

void UMT2StoragePasswordWindow::Open()
{
	Super::Open();
	QuestionWidget->Dismiss();
	WindowPanel->SetVisibility(ESlateVisibility::Visible);
	ClearInputs();
	GetInputs()[0]->SetKeyboardFocus();
}

void UMT2StoragePasswordWindow::Close()
{
	ClearInputs();
	Super::Close();
}

TArray<UEditableTextBox*> UMT2StoragePasswordWidget::GetInputs() const
{
	return {PasswordInput};
}

void UMT2StoragePasswordWidget::Accept()
{
	const FString Password = PasswordInput->GetText().ToString();
	Close();
	if (UMT2StorageComponent* Storage = GetStorage(*this)) { Storage->ServerOpen(Password); }
}

void UMT2StoragePasswordWidget::ShowWrongPassword()
{
	Open();
	WindowPanel->SetVisibility(ESlateVisibility::Collapsed);
	QuestionWidget->Tell(LOCTEXT("WrongPassword", "You entered the wrong password."), [this] { Close(); });
}

TArray<UEditableTextBox*> UMT2StorageChangePasswordWidget::GetInputs() const
{
	return {OldPasswordInput, NewPasswordInput, ConfirmPasswordInput};
}

void UMT2StorageChangePasswordWidget::Accept()
{
	const FString OldPassword = OldPasswordInput->GetText().ToString(), NewPassword = NewPasswordInput->GetText().ToString();
	if (NewPassword != ConfirmPasswordInput->GetText().ToString())
	{
		QuestionWidget->Tell(LOCTEXT("Different", "The passwords have to be identical."));
		return;
	}
	Close();
	if (UMT2StorageComponent* Storage = GetStorage(*this)) { Storage->ServerChangePassword(OldPassword, NewPassword); }
}

#undef LOCTEXT_NAMESPACE
