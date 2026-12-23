/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "UI/MT2PartyMemberWidget.h"

#include "Config/MT2PathSettings.h"
#include "InputCoreTypes.h"
#include "UI/MT2UIStyle.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "Player/MT2PlayerController.h"
#include "Player/MT2PlayerState.h"

void UMT2PartyMemberWidget::NativeConstruct()
{
	Super::NativeConstruct();
	KickButton->OnClicked.AddUniqueDynamic(this, &UMT2PartyMemberWidget::HandleKickClicked);
	KickButton->SetVisibility(ESlateVisibility::Collapsed);
}

FReply UMT2PartyMemberWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// The shield opens the actions for this member next to its row (uiparty.py __ShowStateButton).
	if (bCanBeKicked && InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton &&
		FaceImage->GetCachedGeometry().IsUnderLocation(InMouseEvent.GetScreenSpacePosition()))
	{
		KickButton->SetVisibility(KickButton->IsVisible() ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
		return FReply::Handled();
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

void UMT2PartyMemberWidget::SetMember(const FMT2PartyMemberData& Member, bool bCanKick)
{
	MemberState = Member.PlayerState;
	MemberCharacterId = Member.CharacterId;
	NameText->SetText(FText::FromString(Member.CharacterName));
	HealthBar->SetPercent(Member.MaxHealth > 0.0f
		? FMath::Clamp(Member.Health / Member.MaxHealth, 0.0f, 1.0f) : 0.0f);
	HealthBar->SetToolTipText(FText::Format(
		NSLOCTEXT("MT2Party", "MemberHealth", "HP: {0} / {1}"),
		FText::AsNumber(FMath::RoundToInt(Member.Health)),
		FText::AsNumber(FMath::RoundToInt(Member.MaxHealth))));

	// party_state_leader_01.sub and party_state_normal_01.sub
	const float Left = Member.bLeader ? 178.0f : 244.0f;
	FaceImage->SetBrush(FMT2UIStyle::AtlasBrush(FMT2UIStyle::LoadTexture(UMT2PathSettings::Path(TEXT("UI_WindowsAtlas"))),
		FMT2AtlasRegion(Left, 295.0f, Left + 22.0f, 331.0f)));
	const FText Tip = FText::Format(Member.bLeader
		? NSLOCTEXT("MT2Party", "LeaderTip", "Group leader, level {0}") : NSLOCTEXT("MT2Party", "MemberTip", "Level {0}"),
		FText::AsNumber(Member.Level));
	if (!FaceImage->GetToolTipText().EqualTo(Tip))
	{
		FaceImage->SetToolTipText(Tip);
	}
	bCanBeKicked = bCanKick;
	if (!bCanKick)
	{
		KickButton->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UMT2PartyMemberWidget::HandleKickClicked()
{
	if (AMT2PlayerController* Controller = Cast<AMT2PlayerController>(GetOwningPlayer()))
	{
		if (!MemberCharacterId.IsEmpty()) Controller->RequestKickPartyMemberById(MemberCharacterId);
		else Controller->RequestKickPartyMember(MemberState.Get());
	}
}
