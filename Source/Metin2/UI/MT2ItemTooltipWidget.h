/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#pragma once

#include "CoreMinimal.h"
#include "Items/MT2ItemTypes.h"
#include "UI/MT2TooltipWidget.h"
#include "MT2ItemTooltipWidget.generated.h"

class UMT2ItemTemplate;
class UMT2TooltipSocketWidget;
class AMT2PlayerState;

// Hover tooltip for an inventory/shop item, recreating uitooltip.py: name, description, level requirement, the lines
// of its type (weapon, armor, accessory, consumable), bonuses and sockets. A template can name a Blueprint of its own.
UCLASS(Abstract)
class METIN2_API UMT2ItemTooltipWidget : public UMT2TooltipWidget
{
	GENERATED_BODY()

public:
	// Fills the tooltip for Template (Count for stacks). Viewer colors level requirements by whether
	// the player meets them. ExtraPriceLine, when >= 0, appends a shop price line colored by
	// affordability (green affordable / red not).
	void BuildTooltip(const UMT2ItemTemplate* Template, int32 Count, const AMT2PlayerState* Viewer,
		int64 ShopPrice = -1, const TArray<FMT2ItemBonus>* Bonuses = nullptr,
		const TArray<FMT2MetinSocket>* MetinSockets = nullptr, int32 SkillVnum = 0,
		int32 AutoRecoveryRemainingAmount = INDEX_NONE, const FMT2AccessorySocketState* AccessorySockets = nullptr,
		const FMT2ItemInstanceData* InstanceData = nullptr, int32 ExactVnum = 0);

	// Creates the tooltip of the item (Template->ResolveTooltipClass) and fills it. Returns null for an invalid template. ShopPrice >= 0 appends the affordability price line.
	static UMT2ItemTooltipWidget* Create(
		APlayerController* Owner, const UMT2ItemTemplate* Template, int32 Count,
		const AMT2PlayerState* Viewer, int64 ShopPrice = -1,
		const TArray<FMT2ItemBonus>* Bonuses = nullptr,
		const TArray<FMT2MetinSocket>* MetinSockets = nullptr, int32 SkillVnum = 0,
		int32 AutoRecoveryRemainingAmount = INDEX_NONE, const FMT2AccessorySocketState* AccessorySockets = nullptr,
		const FMT2ItemInstanceData* InstanceData = nullptr, int32 ExactVnum = 0);

	static FString DescribeAccessoryMaterial(const UMT2ItemTemplate* Template);
	static FString AccessoryBonusLines(const UMT2ItemTemplate* Template, int32 FromGrade, int32 ToGrade);

private:
	// Per-type body between the description and the shared stat-bonus footer.
	void AddTypeSpecific(const UMT2ItemTemplate* Template);
	void AddConsumable(const class UMT2ItemUseTemplate* Use);
	// Remaining wear time or time until a timed item disappears.
	void AddLifetime(const UMT2ItemTemplate* Template, const FMT2ItemInstanceData* InstanceData);
	void AddDragonSoul(int32 Vnum, const FMT2ItemInstanceData* InstanceData);
	void AddLimits(const UMT2ItemTemplate* Template, const AMT2PlayerState* Viewer);
	void AddApplies(const UMT2ItemTemplate* Template);
	void AddWearableRaces(const UMT2ItemTemplate* Template);
	void AddMetinSockets(const TArray<FMT2MetinSocket>* MetinSockets);
	void AddAccessorySockets(const UMT2ItemTemplate* Template, const FMT2AccessorySocketState& State);
	void AddSocketRow(EMT2MetinSocketType Type, const UMT2ItemTemplate* Material,
		const FString& Bonuses, int32 RemainingSeconds = 0, bool bFilled = true);

	// Human-readable "STR +5" / "Movement Speed +10%" for an APPLY ordinal (shared with equip logic).
	static FString FormatApply(int32 ApplyType, int32 Value);

	// One for each socket.
	UPROPERTY(EditAnywhere, Category = "Tooltip")
	TSubclassOf<UMT2TooltipSocketWidget> SocketClass;

	// Old client colors.
	UPROPERTY(EditAnywhere, Category = "Tooltip|Colors") FLinearColor TitleColor = FLinearColor::FromSRGBColor(FColor(242, 231, 193));
	// The name of an item with bonuses.
	UPROPERTY(EditAnywhere, Category = "Tooltip|Colors") FLinearColor BonusTitleColor = FLinearColor::FromSRGBColor(FColor(255, 200, 0));
	UPROPERTY(EditAnywhere, Category = "Tooltip|Colors") FLinearColor NormalColor = FLinearColor::FromSRGBColor(FColor(194, 194, 194));
	UPROPERTY(EditAnywhere, Category = "Tooltip|Colors") FLinearColor PositiveColor = FLinearColor::FromSRGBColor(FColor(138, 185, 142));
	UPROPERTY(EditAnywhere, Category = "Tooltip|Colors") FLinearColor NegativeColor = FLinearColor::FromSRGBColor(FColor(230, 121, 118));
	// The highest value a bonus can have.
	UPROPERTY(EditAnywhere, Category = "Tooltip|Colors") FLinearColor MaxBonusColor = FLinearColor(0.72f, 0.38f, 0.95f);
	UPROPERTY(EditAnywhere, Category = "Tooltip|Colors") FLinearColor RaceColor = FLinearColor::White;
};
