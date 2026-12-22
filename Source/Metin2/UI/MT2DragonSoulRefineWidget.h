/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "CoreMinimal.h"
#include "Items/DragonSoul/MT2DragonSoulTypes.h"
#include "UI/MT2NativeWindow.h"
#include "MT2DragonSoulRefineWidget.generated.h"

class UMT2DragonSoulComponent;

// The original refinement window. The first stone decides how many are needed; the server checks everything again.
UCLASS()
class METIN2_API UMT2DragonSoulRefineWidget : public UMT2NativeWindow
{
	GENERATED_BODY()

public:
	UMT2DragonSoulRefineWidget(const FObjectInitializer& ObjectInitializer);
	void OpenFor(AActor* InNpc);
	virtual void Close() override;
	void AddStone(int32 BagSlot);
	// True when the item is a refining bean, whether or not it could be added.
	bool AddBean(int32 InventorySlot);

protected:
	virtual void BuildContent() override;
	virtual void HandleCellClicked(int32 Cell, bool bRightButton) override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	UFUNCTION() void HandleStonesChanged();
	UFUNCTION() void HandleGrade() { SetKind(EMT2DragonSoulRefineKind::Grade); }
	UFUNCTION() void HandleStep() { SetKind(EMT2DragonSoulRefineKind::Step); }
	UFUNCTION() void HandleStrength() { SetKind(EMT2DragonSoulRefineKind::Strength); }
	UFUNCTION() void HandleRefine();
	void HandleFinished(int32 InResultSlot);

	void SetKind(EMT2DragonSoulRefineKind NewKind);
	void Refresh();
	// Stones needed for the current recipe and its fee; zero when the stone cannot be refined further.
	int32 GetRequirements(const FMT2DragonSoulKey& Key, int32& OutFee) const;
	bool Say(const FText& Message) const;

	EMT2DragonSoulRefineKind Kind = EMT2DragonSoulRefineKind::Grade;
	TArray<int32> Stones;
	int32 BeanSlot = INDEX_NONE;
	int32 ResultSlot = INDEX_NONE;
	TWeakObjectPtr<AActor> Npc;
	TWeakObjectPtr<UMT2DragonSoulComponent> BoundStones;

	UPROPERTY(Transient) TArray<TObjectPtr<UButton>> KindButtons;
	UPROPERTY(Transient) TObjectPtr<UButton> RefineButton;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> FeeText;
};
