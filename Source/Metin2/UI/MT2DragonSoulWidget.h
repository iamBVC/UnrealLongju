/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "CoreMinimal.h"
#include "UI/MT2WindowWidget.h"
#include "MT2DragonSoulWidget.generated.h"

class UMT2CursorCarrySubsystem;
class UMT2DragonSoulComponent;
class UMT2DragonSoulRefineWidget;
class UTextBlock;
class UWidgetSwitcher;
struct FMT2ItemSlot;

// The original "Dragon Stone Alchemy" window: one of the two sets on top, one page of the bag below.
UCLASS(Abstract)
class METIN2_API UMT2DragonSoulWidget : public UMT2WindowWidget
{
	GENERATED_BODY()

public:
	UMT2DragonSoulWidget(const FObjectInitializer& ObjectInitializer);
	virtual void Open() override;
	// Right-clicked stones go there while it is open.
	void SetRefineWidget(UMT2DragonSoulRefineWidget* Widget) { RefineWidget = Widget; }

	static UMT2DragonSoulComponent* GetStones(const UUserWidget& Widget);
	static UTexture2D* LoadStoneIcon(const UObject* Context, int32 Vnum);
	static UWidget* MakeStoneTooltip(const UUserWidget& Widget, const FMT2ItemSlot& Stone);

protected:
	virtual void NativeOnInitialized() override;
	virtual int32 GetSlotCount() const override;
	virtual void HandleCellClicked(int32 Cell, bool bRightButton) override;

private:
	UFUNCTION() void Refresh();
	UFUNCTION() void HandleEarth() { ShowSet(0); }
	UFUNCTION() void HandleSky() { ShowSet(1); }
	UFUNCTION() void HandleType0() { ShowPage(0, Grade); }
	UFUNCTION() void HandleType1() { ShowPage(1, Grade); }
	UFUNCTION() void HandleType2() { ShowPage(2, Grade); }
	UFUNCTION() void HandleType3() { ShowPage(3, Grade); }
	UFUNCTION() void HandleType4() { ShowPage(4, Grade); }
	UFUNCTION() void HandleType5() { ShowPage(5, Grade); }
	UFUNCTION() void HandleGrade0() { ShowPage(Type, 0); }
	UFUNCTION() void HandleGrade1() { ShowPage(Type, 1); }
	UFUNCTION() void HandleGrade2() { ShowPage(Type, 2); }
	UFUNCTION() void HandleGrade3() { ShowPage(Type, 3); }
	UFUNCTION() void HandleGrade4() { ShowPage(Type, 4); }
	UFUNCTION() void HandleActivate();

	void ShowSet(int32 NewSet);
	void ShowPage(int32 NewType, int32 NewGrade);
	int32 GetStoneSlot(int32 Cell) const;
	void PlaceCarried(UMT2CursorCarrySubsystem& Carry, int32 Slot);
	void AskEquip(int32 BagSlot, int32 SetSlot);
	void AskRemove(int32 SetSlot, int32 BagSlot, int32 ExtractorSlot);

	int32 Set = 0;
	int32 Type = 0;
	int32 Grade = 0;

	TWeakObjectPtr<UMT2DragonSoulRefineWidget> RefineWidget;
	UPROPERTY(Transient) TArray<TObjectPtr<UButton>> SetButtons;
	UPROPERTY(Transient) TArray<TObjectPtr<UButton>> GradeButtons;

	// In the order of the tabs.
	UPROPERTY(EditDefaultsOnly, Category = "Dragon Stones") TArray<FText> TypeNames;
	UPROPERTY(EditDefaultsOnly, Category = "Dragon Stones") FLinearColor ExpiredTint = FLinearColor(0.35f, 0.35f, 0.35f);

	UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> EarthButton;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> SkyButton;
	// One picture of the tabs per chosen type.
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UWidgetSwitcher> TypeTabs;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UTextBlock> TypeText;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> TypeButton0;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> TypeButton1;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> TypeButton2;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> TypeButton3;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> TypeButton4;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> TypeButton5;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> GradeButton0;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> GradeButton1;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> GradeButton2;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> GradeButton3;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> GradeButton4;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> ActivateButton;
};
