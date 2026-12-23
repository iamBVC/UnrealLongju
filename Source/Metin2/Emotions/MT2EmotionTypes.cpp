/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/


#include "Emotions/MT2EmotionTypes.h"

#include "Config/MT2PathSettings.h"
#include "Engine/Texture2D.h"
#include "UI/MT2UIStyle.h"

#define LOCTEXT_NAMESPACE "MT2Emotions"

namespace
{
	const TCHAR* GetIconName(EMT2Emotion Emotion)
	{
		switch (Emotion)
		{
		case EMT2Emotion::Congratulation: return TEXT("congratulation");
		case EMT2Emotion::Forgive: return TEXT("forgive");
		case EMT2Emotion::Angry: return TEXT("angry");
		case EMT2Emotion::Attractive: return TEXT("attractive");
		case EMT2Emotion::Sad: return TEXT("sad");
		case EMT2Emotion::Shy: return TEXT("shy");
		case EMT2Emotion::Cheerup: return TEXT("cheerup");
		case EMT2Emotion::Banter: return TEXT("banter");
		case EMT2Emotion::Joy: return TEXT("joy");
		case EMT2Emotion::Dance1: return TEXT("dance1");
		case EMT2Emotion::Dance2: return TEXT("dance2");
		case EMT2Emotion::Dance3: return TEXT("dance3");
		case EMT2Emotion::Dance4: return TEXT("dance4");
		case EMT2Emotion::Dance5: return TEXT("dance5");
		case EMT2Emotion::Dance6: return TEXT("dance6");
		default: return nullptr;
		}
	}

	// The other icons are pieces of windows.dds (ui/game/windows/emotion_*.sub).
	FMT2AtlasRegion GetIconRegion(EMT2Emotion Emotion)
	{
		switch (Emotion)
		{
		case EMT2Emotion::Cheers1: return FMT2AtlasRegion(442, 152, 474, 184);
		case EMT2Emotion::Cheers2: return FMT2AtlasRegion(474, 152, 506, 184);
		case EMT2Emotion::Clap: return FMT2AtlasRegion(156, 195, 188, 227);
		case EMT2Emotion::FrenchKiss: return FMT2AtlasRegion(188, 195, 220, 227);
		case EMT2Emotion::Kiss: return FMT2AtlasRegion(220, 195, 252, 227);
		case EMT2Emotion::Slap: return FMT2AtlasRegion(252, 195, 284, 227);
		default: return FMT2AtlasRegion();
		}
	}
}

FSlateBrush FMT2EmotionDefinition::MakeIconBrush() const
{
	if (const TCHAR* Icon = GetIconName(Id))
	{
		return FMT2UIStyle::TextureBrush(LoadObject<UTexture2D>(nullptr,
			*UMT2PathSettings::Format(TEXT("EmotionIcon"), TEXT("%s%s"), Icon, Icon)));
	}
	return FMT2UIStyle::AtlasBrush(
		FMT2UIStyle::LoadTexture(UMT2PathSettings::Path(TEXT("UI_WindowsAtlas"))), GetIconRegion(Id));
}

const TArray<FMT2EmotionDefinition>& MT2Emotions::GetAll()
{
	static const TArray<FMT2EmotionDefinition> Emotions = {
		{EMT2Emotion::Clap, LOCTEXT("Clap", "Clap"), TEXT("clap"), TEXT("clap")},
		{EMT2Emotion::Congratulation, LOCTEXT("Congratulation", "Approval"), TEXT("congratulation"), TEXT("congratulation")},
		{EMT2Emotion::Forgive, LOCTEXT("Forgive", "Forgiveness"), TEXT("forgive"), TEXT("forgive")},
		{EMT2Emotion::Angry, LOCTEXT("Angry", "Aggravating"), TEXT("angry"), TEXT("angry")},
		{EMT2Emotion::Attractive, LOCTEXT("Attractive", "Seduction"), TEXT("attractive"), TEXT("attractive")},
		{EMT2Emotion::Sad, LOCTEXT("Sad", "Sad"), TEXT("sad"), TEXT("sad")},
		{EMT2Emotion::Shy, LOCTEXT("Shy", "Rejection"), TEXT("shy"), TEXT("shy")},
		{EMT2Emotion::Cheerup, LOCTEXT("Cheerup", "Cheer"), TEXT("cheerup"), TEXT("cheerup")},
		{EMT2Emotion::Banter, LOCTEXT("Banter", "Sneering"), TEXT("banter"), TEXT("banter")},
		{EMT2Emotion::Joy, LOCTEXT("Joy", "Joy"), TEXT("joy"), TEXT("joy")},
		{EMT2Emotion::Cheers1, LOCTEXT("Cheers1", "Cheers 1"), TEXT("cheer1"), TEXT("cheers"), 0},
		{EMT2Emotion::Cheers2, LOCTEXT("Cheers2", "Cheers 2"), TEXT("cheer2"), TEXT("cheers"), 1},
		{EMT2Emotion::Dance1, LOCTEXT("Dance1", "Dance 1"), TEXT("dance1"), TEXT("dance"), 0},
		{EMT2Emotion::Dance2, LOCTEXT("Dance2", "Dance 2"), TEXT("dance2"), TEXT("dance"), 1},
		{EMT2Emotion::Dance3, LOCTEXT("Dance3", "Dance 3"), TEXT("dance3"), TEXT("dance"), 2},
		{EMT2Emotion::Dance4, LOCTEXT("Dance4", "Dance 4"), TEXT("dance4"), TEXT("dance"), 3},
		{EMT2Emotion::Dance5, LOCTEXT("Dance5", "Dance 5"), TEXT("dance5"), TEXT("dance"), 4},
		{EMT2Emotion::Dance6, LOCTEXT("Dance6", "Gumsan Style"), TEXT("dance6"), TEXT("dance"), 5},
		{EMT2Emotion::Kiss, LOCTEXT("Kiss", "Kiss"), TEXT("kiss"), TEXT("kiss_with_"), 0, TEXT("kiss_with_"), true, true},
		{EMT2Emotion::FrenchKiss, LOCTEXT("FrenchKiss", "French Kiss"), TEXT("french_kiss"),
			TEXT("french_kiss_with_"), 0, TEXT("french_kiss_with_"), true, true},
		{EMT2Emotion::Slap, LOCTEXT("Slap", "Hit"), TEXT("slap"), TEXT("slap_hit"), 0, TEXT("slap_hurt")},
	};
	return Emotions;
}

const FMT2EmotionDefinition* MT2Emotions::Find(EMT2Emotion Emotion)
{
	return GetAll().FindByPredicate([Emotion](const FMT2EmotionDefinition& Entry) { return Entry.Id == Emotion; });
}

const FMT2EmotionDefinition* MT2Emotions::FindByCommand(const FString& Command)
{
	FString Name = Command.TrimStartAndEnd();
	Name.RemoveFromStart(TEXT("/"));
	return GetAll().FindByPredicate([&Name](const FMT2EmotionDefinition& Entry)
		{ return Name.Equals(Entry.Command, ESearchCase::IgnoreCase); });
}

#undef LOCTEXT_NAMESPACE
