/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/


#pragma once

#include "CoreMinimal.h"
#include "Styling/SlateBrush.h"
#include "MT2EmotionTypes.generated.h"

// Values of the original emotion.py. Quick slots store them, so they must not change.
UENUM(BlueprintType)
enum class EMT2Emotion : uint8
{
	None = 0,
	Clap = 1,
	Congratulation = 2,
	Forgive = 3,
	Angry = 4,
	Attractive = 5,
	Sad = 6,
	Shy = 7,
	Cheerup = 8,
	Banter = 9,
	Joy = 10,
	Cheers1 = 11,
	Cheers2 = 12,
	Dance1 = 13,
	Dance2 = 14,
	Dance3 = 15,
	Dance4 = 16,
	Dance5 = 17,
	Dance6 = 18,
	Kiss = 51,
	FrenchKiss = 52,
	Slap = 53
};

struct METIN2_API FMT2EmotionDefinition
{
	EMT2Emotion Id = EMT2Emotion::None;
	FText DisplayName;
	// What the player can type in the chat, without the slash.
	const TCHAR* Command = nullptr;
	// Action and variant in the "action" set of the character's animations. With a partner, the
	// action of the one who starts it; kisses are completed with the race of the other player.
	const TCHAR* Action = nullptr;
	int32 Variant = 0;
	const TCHAR* PartnerAction = nullptr;
	bool bNeedsOppositeSex = false;
	// Neither player can move until the motion is over.
	bool bHoldsPlayers = false;

	// Performed together with another player.
	bool HasPartner() const { return PartnerAction != nullptr; }
	bool IsKiss() const { return bNeedsOppositeSex; }
	FSlateBrush MakeIconBrush() const;
};

namespace MT2Emotions
{
	METIN2_API const TArray<FMT2EmotionDefinition>& GetAll();
	METIN2_API const FMT2EmotionDefinition* Find(EMT2Emotion Emotion);
	// Accepts the text with or without the slash.
	METIN2_API const FMT2EmotionDefinition* FindByCommand(const FString& Command);
}
