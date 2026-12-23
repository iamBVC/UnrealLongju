/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "CoreMinimal.h"
#include "UI/MT2UserWidget.h"
#include "MT2NativeWindow.generated.h"

class UButton;
class UCanvasPanel;
class UCanvasPanelSlot;
class UEditableTextBox;
class UImage;
class UTextBlock;
class UTexture2D;

// Draggable window built in code on the original client's fixed-size background art or on its common
// board: title bar, item cells, buttons and a yes/no question. Derived windows add their parts in BuildContent.
UCLASS(Abstract)
class METIN2_API UMT2NativeWindow : public UMT2UserWidget
{
	GENERATED_BODY()

public:
	virtual void Open();
	virtual void Close();
	bool IsOpen() const { return GetVisibility() != ESlateVisibility::Collapsed; }

protected:
	static constexpr float CellSize = 32.0f;

	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	virtual void BuildContent() {}
	virtual void HandleCellClicked(int32 Cell, bool bRightButton) {}

	// Cells are numbered in the order they are added.
	void AddCell(const FVector2D& Position);
	void SetCell(int32 Cell, UTexture2D* Icon, UWidget* Tooltip = nullptr, const FLinearColor& Tint = FLinearColor::White);
	int32 GetCellCount() const { return CellIcons.Num(); }
	// Art names without the T_ prefix; the size is that of the art.
	UButton* AddButton(const FString& Normal, const FString& Hovered, const FString& Pressed,
		const FVector2D& Position, const FText& Label = FText::GetEmpty());
	static void SetButtonArt(UButton* Button, const FString& Normal, const FString& Hovered, const FString& Pressed);
	UTextBlock* AddLabel(const FVector2D& Position, const FVector2D& Size, ETextJustify::Type Justification);
	UImage* AddImage(UTexture2D* Texture, const FVector2D& Position);
	UTexture2D* LoadArt(const FString& Name) const { return LoadArtTexture(Name); }
	// How many cells an icon covers, downwards.
	void SetCellHeight(int32 Cell, int32 HeightInCells);
	// The original client's middle button.
	UButton* AddTextButton(const FText& Label, const FVector2D& Position);
	void Ask(const FText& Question, TFunction<void()> OnYes, TFunction<void()> OnNo = nullptr);
	// Same question with a line of text to fill in.
	void AskText(const FText& Question, const FString& InitialText, TFunction<void(const FString&)> OnYes, TFunction<void()> OnNo = nullptr);
	void DismissQuestion();

	FText Title;
	FString BackgroundArt;
	// Windows without background art get the common board in this size.
	FVector2D BoardSize = FVector2D::ZeroVector;
	FVector2D TitlePosition = FVector2D(8.0, 7.0);
	// 0: the window without its sides.
	float TitleWidth = 0.0f;
	float TitleTextOffset = 0.0f;
	// Centre of the window relative to the centre of the screen.
	FVector2D StartPosition = FVector2D::ZeroVector;

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> Window;

private:
	static UTexture2D* LoadArtTexture(const FString& Name);
	UFUNCTION()
	void HandleCloseClicked() { Close(); }
	UFUNCTION()
	void HandleYes();
	UFUNCTION()
	void HandleNo();
	UFUNCTION()
	void HandleAnswerCommitted(const FText& Text, ETextCommit::Type CommitMethod);

	static constexpr float TitleBarBottom = 30.0f;

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanelSlot> WindowSlot;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UImage>> CellIcons;
	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> QuestionPanel;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> QuestionText;
	UPROPERTY(Transient)
	TObjectPtr<UEditableTextBox> AnswerBox;

	TArray<FVector2D> CellPositions;
	TFunction<void()> PendingAnswer;
	TFunction<void()> PendingRefusal;
	bool bDragging = false;
	FVector2D DragStartMouse = FVector2D::ZeroVector;
	FVector2D DragStartPosition = FVector2D::ZeroVector;
};
