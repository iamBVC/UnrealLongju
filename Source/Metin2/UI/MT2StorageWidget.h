/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "CoreMinimal.h"
#include "UI/MT2WindowWidget.h"
#include "MT2StorageWidget.generated.h"

class UEditableTextBox;
class UMT2StorageComponent;

// The original storeroom window. Follows UMT2StorageComponent::GetView.
UCLASS(Abstract)
class METIN2_API UMT2StorageWidget : public UMT2WindowWidget
{
	GENERATED_BODY()

public:
	void ShowView();
	// Asks the server; the window disappears with the view.
	virtual void Close() override;
	void SelectPage(int32 NewPage);

protected:
	virtual void NativeOnInitialized() override;
	virtual int32 GetSlotCount() const override;
	virtual int32 GetSlotColumns() const override;
	virtual void HandleCellClicked(int32 Cell, bool bRightButton) override;

private:
	UFUNCTION() void HandleFirstPage() { SelectPage(0); }
	UFUNCTION() void HandleSecondPage() { SelectPage(1); }
	UFUNCTION() void HandleThirdPage() { SelectPage(2); }
	UFUNCTION() void HandleChangePassword();
	UFUNCTION() void HandleCloseStorage() { Close(); }
	void Refresh();

	int32 Page = 0;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UButton>> PageButtons;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> FirstPageButton;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> SecondPageButton;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> ThirdPageButton;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> ChangePasswordButton;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> CloseButton;
};

// Common part of the two password dialogs.
UCLASS(Abstract)
class METIN2_API UMT2StoragePasswordWindow : public UMT2WindowWidget
{
	GENERATED_BODY()

public:
	virtual void Open() override;
	virtual void Close() override;

protected:
	virtual void NativeOnInitialized() override;
	virtual TArray<UEditableTextBox*> GetInputs() const { return {}; }
	virtual void Accept() {}

private:
	UFUNCTION() void HandleTextChanged(const FText& Text);
	UFUNCTION() void HandleCommitted(const FText& Text, ETextCommit::Type CommitMethod);
	UFUNCTION() void HandleOk() { Accept(); }
	UFUNCTION() void HandleCancel() { Close(); }
	void ClearInputs();

	UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> OkButton;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> CancelButton;
};

UCLASS(Abstract)
class METIN2_API UMT2StoragePasswordWidget : public UMT2StoragePasswordWindow
{
	GENERATED_BODY()

public:
	void ShowWrongPassword();

protected:
	virtual TArray<UEditableTextBox*> GetInputs() const override;
	virtual void Accept() override;

private:
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UEditableTextBox> PasswordInput;
};

UCLASS(Abstract)
class METIN2_API UMT2StorageChangePasswordWidget : public UMT2StoragePasswordWindow
{
	GENERATED_BODY()

protected:
	virtual TArray<UEditableTextBox*> GetInputs() const override;
	virtual void Accept() override;

private:
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UEditableTextBox> OldPasswordInput;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UEditableTextBox> NewPasswordInput;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UEditableTextBox> ConfirmPasswordInput;
};
