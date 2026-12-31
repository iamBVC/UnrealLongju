/*

- Copyright © 2026 Castellese Brian Vincenzo.
- Licensed under the PolyForm Noncommercial License 1.0.0.
- Commercial use and resale require separate written permission.
- See LICENSE for the complete terms.

*/

#include "Importers/MT2ItemImporter.h"
#include "Items/Templates/MT2ItemUseAbilityUpTemplate.h"
#include "Items/Templates/MT2ItemUseAffectTemplate.h"
#include "Items/Templates/MT2ItemUseInvisibilityTemplate.h"
#include "Items/Templates/MT2ItemUseDewTemplate.h"
#include "Items/Templates/MT2ItemArmorTemplate.h"
#include "Items/Templates/MT2ItemAutoRecoveryTemplate.h"
#include "Items/Templates/MT2ItemAutoUseTemplate.h"
#include "Items/Templates/MT2ItemBeltTemplate.h"
#include "Items/Templates/MT2ItemBlendTemplate.h"
#include "Items/Templates/MT2ItemCampfireTemplate.h"
#include "Items/Templates/MT2ItemContainerTemplate.h"
#include "Items/Templates/MT2ItemCostumeTemplate.h"
#include "Items/Templates/MT2ItemDragonSoulTemplate.h"
#include "Items/Templates/MT2ItemEquipmentTemplate.h"
#include "Items/Templates/MT2ItemExtractTemplate.h"
#include "Items/Templates/MT2ItemFishTemplate.h"
#include "Items/Templates/MT2ItemGiftBoxTemplate.h"
#include "Items/Templates/MT2ItemGoldTemplate.h"
#include "Items/Templates/MT2ItemHairTemplate.h"
#include "Items/Templates/MT2ItemLootCrateTemplate.h"
#include "Items/Templates/MT2ItemLotteryTemplate.h"
#include "Items/Templates/MT2ItemMaterialTemplate.h"
#include "Items/Templates/MT2ItemMetinStoneTemplate.h"
#include "Items/Templates/MT2ItemMetinRemovalTemplate.h"
#include "Items/Templates/MT2ItemSocketCleanerTemplate.h"
#include "Items/Templates/MT2ItemPickTemplate.h"
#include "Items/Templates/MT2ItemPolymorphTemplate.h"
#include "Items/Templates/MT2ItemQuestTemplate.h"
#include "Items/Templates/MT2ItemUniqueSpecialRideTemplate.h"
#include "Items/Templates/MT2ItemUseTalismanTemplate.h"
#include "Items/Templates/MT2ItemExtractTemplate.h"
#include "Items/Templates/MT2ItemUseTimeChargeFixedTemplate.h"
#include "Items/Templates/MT2ItemUseTimeChargePercentTemplate.h"
#include "Items/Templates/MT2ItemRefinementScrollTemplate.h"
#include "Items/Templates/MT2ItemResourceTemplate.h"
#include "Items/Templates/MT2ItemRingTemplate.h"
#include "Items/Templates/MT2ItemRodTemplate.h"
#include "Items/Templates/MT2ItemSecondaryCoinTemplate.h"
#include "Items/Templates/MT2ItemSkillBookTemplate.h"
#include "Items/Templates/MT2ItemSkillForgetTemplate.h"
#include "Items/Templates/MT2ItemSpecialDragonSoulTemplate.h"
#include "Items/Templates/MT2ItemSpecialTemplate.h"
#include "Items/Templates/MT2ItemToolTemplate.h"
#include "Items/Templates/MT2ItemTotemTemplate.h"
#include "Items/Templates/MT2ItemTreasureBoxTemplate.h"
#include "Items/Templates/MT2ItemTreasureKeyTemplate.h"
#include "Items/Templates/MT2ItemUniqueTemplate.h"
#include "Items/Templates/MT2ItemUseBaitTemplate.h"
#include "Items/Templates/MT2ItemUseAddRareBonusTemplate.h"
#include "Items/Templates/MT2ItemBeginnerBonusAdditionTemplate.h"
#include "Items/Templates/MT2ItemBeginnerBonusRerollTemplate.h"
#include "Items/Templates/MT2ItemLevelChestBonusRerollTemplate.h"
#include "Items/Templates/MT2ItemUseChangeRareBonusesTemplate.h"
#include "Items/Templates/MT2ItemUseRecipeTemplate.h"
#include "Items/Templates/MT2ItemUseCreateStoneTemplate.h"
#include "Items/Templates/MT2ItemUseTemplate.h"
#include "Items/Templates/MT2ItemRecoveryTemplate.h"
#include "Items/Templates/MT2ItemUsePotionNoDelayTemplate.h"
#include "Items/Templates/MT2ItemUsePotionContinueTemplate.h"
#include "Items/Templates/MT2ItemWeaponTemplate.h"
#include "Items/MT2ItemTemplateResolver.h"
#include "Items/Use/MT2DetectorItemTemplate.h"
#include "Items/Use/MT2FestivalBonusItemTemplate.h"
#include "Items/Use/MT2FireworkItemTemplate.h"
#include "Items/Use/MT2StatResetItemTemplate.h"
#include "Items/Use/MT2StoredYangItemTemplate.h"
#include "Items/Use/MT2PrivateShopItemTemplate.h"
#include "Items/Use/MT2TimedEffectItemTemplate.h"
#include "Items/Use/MT2WhiteFlagItemTemplate.h"
#include "Items/Use/MT2WeddingRingItemTemplate.h"
#include "Items/Use/MT2GrandMasterTrainingItemTemplate.h"
#include "Items/Use/MT2HairDyeItemTemplate.h"
#include "Items/Use/MT2HorseTrainingBookItemTemplate.h"
#include "Items/Use/MT2KarmaIncreaseItemTemplate.h"
#include "Items/Use/MT2KarmaRecoveryItemTemplate.h"
#include "Items/Use/MT2PolymorphRemovalItemTemplate.h"
#include "Items/Use/MT2RandomRewardItemTemplate.h"
#include "Items/Use/MT2ResourceRefillItemTemplate.h"
#include "Items/Use/MT2RewardGroupItemTemplate.h"
#include "Items/Use/MT2SkillTrainingBookItemTemplate.h"
#include "Skills/MT2SkillDefinition.h"
#include "Skills/MT2SkillTypes.h"

#include "Characters/MT2CharacterAppearanceSettings.h"
#include "Config/MT2GameplaySettings.h"
#include "Config/MT2PathSettings.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "MT2AssetScanner.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "FileHelpers.h"
#include "HAL/FileManager.h"
#include "Importers/MT2ItemProtoReader.h"
#include "Items/MT2Item.h"
#include "Items/MT2ItemTemplate.h"
#include "Loot/MT2LootTable.h"
#include "Items/Use/MT2HorseBookItemTemplate.h"
#include "Items/Use/MT2HorseCareItemTemplate.h"
#include "Items/Use/MT2MobLureItemTemplate.h"
#include "Items/Use/MT2MountItemTemplate.h"
#include "Core/MT2VnumRegistry.h"
#include "Mobs/MT2Mob.h"
#include "Mounts/MT2MountDefinition.h"
#include "Stats/MT2CombatStatsComponent.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/FileHelper.h"
#include "Misc/Crc.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Misc/ScopedSlowTask.h"
#include "Internationalization/Regex.h"
#include "Materials/MaterialInstanceConstant.h"
#include "Materials/MaterialInterface.h"
#include "UObject/SavePackage.h"
#include "UObject/UObjectHash.h"
#include "Importers/MT2ItemReferenceResolver.h"
#include "Importers/MT2LegacyTextFile.h"
#include "Importers/MT2MobImporter.h"

namespace
{
	struct FParsedLootCrateGroup
	{
		bool bIndependentRolls = false;
		TArray<FMT2ImportedLootCrateReward> Rewards;
	};

	struct FParsedMountItem
	{
		int32 MountVnum = 0;
		int32 DurationSeconds = 0;
		int32 MinimumPlayerLevel = 0;
		bool bConsumeItem = false;
		FMT2ItemApply Bonus;
	};

	int32 ParseIntegerProduct(const FString& Expression)
	{
		TArray<FString> Factors;
		Expression.ParseIntoArray(Factors, TEXT("*"), true);
		int64 Result = 1;
		for (FString Factor : Factors)
		{
			Factor.TrimStartAndEndInline();
			if (!Factor.IsNumeric())
			{
				return 0;
			}
			Result *= FCString::Atoi64(*Factor);
		}
		return static_cast<int32>(FMath::Clamp<int64>(Result, 0, MAX_int32));
	}

	TMap<int32, FParsedMountItem> LoadMountItems(
		const FString& SourceRoot, TArray<FString>& Warnings)
	{
		const FString DevelopmentRoot = FPaths::ConvertRelativePathToFull(SourceRoot / TEXT("../.."));
		const TArray<FString> QuestRoots = {
			SourceRoot / UMT2PathSettings::Path(TEXT("Part_locale_en_quest")),
			SourceRoot / UMT2PathSettings::Path(TEXT("Part_quest")),
			DevelopmentRoot / UMT2PathSettings::Path(TEXT("Part_my_server_server_src_share_locale_italy_quest")),
			UMT2PathSettings::Path(TEXT("Legacy_quest"))
		};

		TMap<int32, FParsedMountItem> Result;
		TSet<FString> LoadedPaths;
		const FRegexPattern RowPattern(
			TEXT("\\[(\\d+)\\]\\s*=\\s*\\{\\s*(\\d+)\\s*,\\s*([^,]+),\\s*apply\\.([A-Z0-9_]+)\\s*,\\s*(-?\\d+)\\s*,\\s*(\\d+)\\s*,\\s*(true|false)"));
		// The names of the quest scripts' `apply` table used by the ride tables.
		const TMap<FString, EMT2ItemBonusType> BonusTypes = {
			{TEXT("MAX_HP"), static_cast<EMT2ItemBonusType>(1)}, {TEXT("MOV_SPEED"), static_cast<EMT2ItemBonusType>(8)},
			{TEXT("CRITICAL_PCT"), static_cast<EMT2ItemBonusType>(15)}, {TEXT("ATT_GRADE_BONUS"), static_cast<EMT2ItemBonusType>(53)},
			{TEXT("DEF_GRADE_BONUS"), static_cast<EMT2ItemBonusType>(54)}, {TEXT("ATTBONUS_MONSTER"), static_cast<EMT2ItemBonusType>(63)},
			{TEXT("MALL_DEFBONUS"), static_cast<EMT2ItemBonusType>(65)}, {TEXT("MALL_EXPBONUS"), static_cast<EMT2ItemBonusType>(66)}};
		for (const FString& QuestRoot : QuestRoots)
		{
			for (const TCHAR* FileName : { TEXT("ride.quest"), TEXT("ride_upgradable.quest"),
				TEXT("ride_mystery_boxes.quest"), TEXT("ride_ramadan.quest"), TEXT("ride_halloween.quest"), TEXT("ride_xmas.quest") })
			{
				const FString Path = FPaths::ConvertRelativePathToFull(QuestRoot / FileName);
				if (LoadedPaths.Contains(Path) || !IFileManager::Get().FileExists(*Path))
				{
					continue;
				}
				LoadedPaths.Add(Path);
				FString Content;
				if (!FFileHelper::LoadFileToString(Content, *Path))
				{
					continue;
				}
				FRegexMatcher Matcher(RowPattern, Content);
				while (Matcher.FindNext())
				{
					const int32 ItemVnum = FCString::Atoi(*Matcher.GetCaptureGroup(1));
					FParsedMountItem& MountItem = Result.FindOrAdd(ItemVnum);
					MountItem.MountVnum = FCString::Atoi(*Matcher.GetCaptureGroup(2));
					MountItem.DurationSeconds = ParseIntegerProduct(Matcher.GetCaptureGroup(3));
					if (const EMT2ItemBonusType* Type = BonusTypes.Find(Matcher.GetCaptureGroup(4)))
					{
						MountItem.Bonus.Type = *Type;
						MountItem.Bonus.Value = FCString::Atoi(*Matcher.GetCaptureGroup(5));
					}
					else
					{
						Warnings.Add(FString::Printf(TEXT("%d: unknown mount bonus '%s'."), ItemVnum, *Matcher.GetCaptureGroup(4)));
					}
					MountItem.MinimumPlayerLevel = FCString::Atoi(*Matcher.GetCaptureGroup(6));
					MountItem.bConsumeItem = Matcher.GetCaptureGroup(7).Equals(
						TEXT("true"), ESearchCase::IgnoreCase);
				}
			}
		}
		if (Result.IsEmpty())
		{
			Warnings.Add(TEXT("ride.quest tables were not found; mount items were not configured."));
		}
		return Result;
	}

	TMap<int32, FMT2RefinementRecipe> LoadRefinementRecipes(
		const FString& SourceRoot, TArray<FString>& Warnings)
	{
		const FString DatabasePath = SourceRoot / UMT2PathSettings::Path(TEXT("Part_db"));
		FString Content;
		if (!FFileHelper::LoadFileToString(Content, *DatabasePath))
		{
			Warnings.Add(FString::Printf(
				TEXT("Could not read %s; refinement recipes were not configured."), *DatabasePath));
			return {};
		}

		const int32 TableStart = Content.Find(TEXT("REPLACE INTO `refine_proto`"));
		const int32 TableEnd = TableStart == INDEX_NONE ? INDEX_NONE
			: Content.Find(TEXT("ALTER TABLE `refine_proto` ENABLE KEYS"), ESearchCase::CaseSensitive,
				ESearchDir::FromStart, TableStart);
		if (TableStart == INDEX_NONE || TableEnd == INDEX_NONE)
		{
			Warnings.Add(TEXT("db.sql has no readable refine_proto data block."));
			return {};
		}

		TMap<int32, FMT2RefinementRecipe> Recipes;
		TArray<FString> Lines;
		Content.Mid(TableStart, TableEnd - TableStart).ParseIntoArrayLines(Lines, false);
		for (FString Line : Lines)
		{
			Line.TrimStartAndEndInline();
			if (!Line.StartsWith(TEXT("(")))
			{
				continue;
			}
			Line.RemoveFromStart(TEXT("("));
			while (Line.EndsWith(TEXT(",")) || Line.EndsWith(TEXT(";")))
			{
				Line.LeftChopInline(1);
			}
			Line.RemoveFromEnd(TEXT(")"));

			TArray<FString> Columns;
			Line.ParseIntoArray(Columns, TEXT(","), false);
			if (Columns.Num() != 15)
			{
				continue;
			}

			const int32 RecipeId = FCString::Atoi(*Columns[0]);
			FMT2RefinementRecipe& Recipe = Recipes.Add(RecipeId);
			for (int32 MaterialIndex = 0; MaterialIndex < 5; ++MaterialIndex)
			{
				const int32 Vnum = FCString::Atoi(*Columns[1 + MaterialIndex * 2]);
				const int32 Count = FCString::Atoi(*Columns[2 + MaterialIndex * 2]);
				if (Vnum > 0 && Count > 0)
				{
					FMT2RefinementMaterial& Material = Recipe.Materials.AddDefaulted_GetRef();
					Material.ItemVnum = Vnum;
					Material.Count = Count;
				}
			}
			Recipe.YangCost = FCString::Atoi64(*Columns[11]);
			Recipe.SuccessPercent = FMath::Clamp(FCString::Atoi(*Columns[14]), 0, 100);
		}
		return Recipes;
	}

	bool LoadSpecialItemGroupFile(const FString& SourceRoot, FString& Path, FString& Content)
	{
		const TArray<FString> Candidates = {
			SourceRoot / UMT2PathSettings::Path(TEXT("Part_locale_en_special_item_group")),
			SourceRoot / UMT2PathSettings::Path(TEXT("Part_special_item_group")),
			UMT2PathSettings::Path(TEXT("Legacy_special_item_group"))
		};
		const FString* Found = Candidates.FindByPredicate(
			[](const FString& Candidate) { return IFileManager::Get().FileExists(*Candidate); });
		Path = Found ? *Found : FString();
		return Found && LoadMT2LegacyTextFile(Content, Path);
	}

	// Legacy ITEM_UNIQUE rules: exclusive groups, "special" groups that point to ATTR bonus groups, and lifetimes.
	void ApplyUniqueItemRules(const FString& SourceRoot, TArray<FMT2ItemImportRecord>& Records, TArray<FString>& Warnings)
	{
		struct FGroup
		{
			FString Type;
			FString Effect;
			TArray<TPair<int32, int32>> Rows;
		};
		TArray<TPair<int32, FGroup>> Groups;
		FString Path;
		FString Content;
		if (!LoadSpecialItemGroupFile(SourceRoot, Path, Content))
		{
			Warnings.Add(TEXT("special_item_group.txt was not found; unique item groups were not configured."));
		}
		TArray<FString> Lines;
		Content.ParseIntoArrayLines(Lines);
		for (FString& Line : Lines)
		{
			Line.TrimStartAndEndInline();
			TArray<FString> Tokens;
			Line.ParseIntoArrayWS(Tokens);
			if (Tokens.Num() < 2) continue;
			if (Tokens[0].Equals(TEXT("Vnum"), ESearchCase::IgnoreCase)) { Groups.Emplace(FCString::Atoi(*Tokens[1]), FGroup()); }
			else if (Groups.IsEmpty()) continue;
			else if (Tokens[0].Equals(TEXT("Type"), ESearchCase::IgnoreCase)) { Groups.Last().Value.Type = Tokens[1].ToLower(); }
			else if (Tokens[0].Equals(TEXT("effect"), ESearchCase::IgnoreCase))
			{
				// The path is quoted and holds a space ("d:\\ymir work\\...").
				Groups.Last().Value.Effect = FPaths::GetBaseFilename(Line.Replace(TEXT("\""), TEXT("")).Replace(TEXT("\\"), TEXT("/")));
			}
			else if (Tokens[0].IsNumeric() && Tokens[1].IsNumeric())
			{
				Groups.Last().Value.Rows.Emplace(FCString::Atoi(*Tokens[1]), Tokens.IsValidIndex(2) ? FCString::Atoi(*Tokens[2]) : 0);
			}
		}

		const int32 FirstRewardGroup = 30000;
		for (FMT2ItemImportRecord& Record : Records)
		{
			FMT2ItemDefinition& Definition = Record.Definition;
			if (Definition.ItemType != EMT2ItemType::Unique) continue;
			for (const TPair<int32, FGroup>& Group : Groups)
			{
				const TPair<int32, int32>* Row = Group.Value.Type == TEXT("attr") ? nullptr : Group.Value.Rows.FindByPredicate(
					[&Definition](const TPair<int32, int32>& Entry) { return Entry.Key == Definition.Vnum; });
				if (!Row) continue;
				// Higher numbers are reward tables that merely contain the item. The last group wins, as in the original.
				if (Group.Key < FirstRewardGroup) Record.SpecialItemGroup = Group.Key;
				if (Group.Value.Type != TEXT("special")) continue;
				const TPair<int32, FGroup>* Bonuses = Groups.FindByPredicate([Row](const TPair<int32, FGroup>& Entry)
					{ return Entry.Key == Row->Value && Entry.Value.Type == TEXT("attr"); });
				if (!Bonuses)
				{
					Warnings.Add(FString::Printf(TEXT("%d: bonus group %d was not found."), Definition.Vnum, Row->Value));
					continue;
				}
				Record.EquipEffect = Bonuses->Value.Effect;
				for (const TPair<int32, int32>& Bonus : Bonuses->Value.Rows)
				{
					FMT2ItemApply& Apply = Definition.Applies.AddDefaulted_GetRef();
					Apply.Type = static_cast<EMT2ItemBonusType>(Bonus.Key);
					Apply.Value = Bonus.Value;
				}
			}
			const int32 SubType = Definition.SubType.ToLegacy();
			const int32 Duration = Definition.Values.IsValidIndex(0) ? Definition.Values[0] : 0;
			if (Duration <= 0) continue;
			// Value2 selects seconds of real time or minutes of wear.
			const bool bRealTime = Definition.Values.IsValidIndex(2) && Definition.Values[2] != 0;
			if (!bRealTime && Definition.WearFlags == 0) continue;
			FMT2ItemLimit& Limit = Definition.Limits.AddDefaulted_GetRef();
			Limit.Type = bRealTime ? EMT2ItemLimitType::RealTime : EMT2ItemLimitType::TimerWhileEquipped;
			Limit.Value = bRealTime ? Duration : Duration * 60;
		}
	}

	bool IsRefinementScroll(const FMT2ItemDefinition& Definition)
	{
		return Definition.ItemType == EMT2ItemType::Use && Definition.SubType.Use == EMT2UseSubType::Tuning;
	}

	// Legacy CHARACTER::DoRefineWithScroll: VALUE0 selects the kind of scroll.
	bool PopulateRefinementScroll(const FMT2ItemDefinition& Definition, UMT2ItemRefinementScrollTemplate& Scroll)
	{
		const auto* Empty = GetDefault<UMT2ItemRefinementScrollTemplate>();
		const auto Value = [&Definition](int32 Index) { return Definition.Values.IsValidIndex(Index) ? Definition.Values[Index] : 0; };
		Scroll.AdditionalSuccessPercent = Empty->AdditionalSuccessPercent;
		Scroll.SuccessPercentByLevel = Empty->SuccessPercentByLevel;
		Scroll.MinimumTargetLevel = Empty->MinimumTargetLevel;
		Scroll.MaximumTargetLevel = Empty->MaximumTargetLevel;
		Scroll.bKeepsLevelOnFailure = Empty->bKeepsLevelOnFailure;
		Scroll.bRefinesWeaponTransformations = Empty->bRefinesWeaponTransformations;
		switch (Value(0))
		{
		case 0: // Blessing Scroll: only prevents the destruction.
			return true;
		case 1: // Magic Stone
			Scroll.bKeepsLevelOnFailure = true;
			Scroll.bRefinesWeaponTransformations = true;
			return true;
		case 2: // Dragon Scroll
			Scroll.SuccessPercentByLevel = {100, 75, 65, 55, 45, 40, 35, 25, 20};
			return true;
		case 3: // Scroll of War
			Scroll.SuccessPercentByLevel = {100};
			Scroll.MaximumTargetLevel = 3;
			return true;
		case 4: // Blacksmith Handbook
			Scroll.SuccessPercentByLevel = {100, 100, 90, 80, 70, 60, 50, 30, 20};
			return true;
		case 5: // Memos: VALUE1 is the only level they refine.
			Scroll.SuccessPercentByLevel = {100};
			Scroll.MinimumTargetLevel = Scroll.MaximumTargetLevel = Value(1);
			return true;
		default:
			return false;
		}
	}

	// Effects that the original server ties to special item groups or to single items.
	void PopulateUniqueItemEffects(const FMT2ItemImportRecord& Record, UMT2ItemUniqueTemplate& Unique)
	{
		const UMT2ItemUniqueTemplate* Empty = GetDefault<UMT2ItemUniqueTemplate>();
		Unique.EffectGroup = Record.SpecialItemGroup > 0 ? FName(*FString::Printf(TEXT("SpecialItems.%d"), Record.SpecialItemGroup)) : NAME_None;
		Unique.ExperiencePercent = Empty->ExperiencePercent;
		Unique.PartyExperiencePercent = Empty->PartyExperiencePercent;
		Unique.ItemDropPercent = Empty->ItemDropPercent;
		Unique.YangPercent = Empty->YangPercent;
		Unique.KarmaKillRecoveryPercent = Empty->KarmaKillRecoveryPercent;
		Unique.KarmaTimeRecoveryPercent = Empty->KarmaTimeRecoveryPercent;
		Unique.bImprovesFishing = Empty->bImprovesFishing;
		Unique.bHidesKarmaTitle = Empty->bHidesKarmaTitle;
		Unique.bLostInsteadOfEquipment = Empty->bLostInsteadOfEquipment;
		Unique.MarriageBonus = Empty->MarriageBonus;
		Unique.MarriageBonusByGrade = Empty->MarriageBonusByGrade;
		Unique.bLovebirdFeather = Empty->bLovebirdFeather;
		Unique.bAllowsEmotions = Empty->bAllowsEmotions;
		Unique.bUnderstandsEveryLanguage = Empty->bUnderstandsEveryLanguage;
		Unique.bEnlargesStorage = Empty->bEnlargesStorage;
		const auto SetMarriageBonus = [&Unique](EMT2MarriageBonus Bonus, TArray<int32> ByGrade)
		{
			Unique.MarriageBonus = Bonus;
			Unique.MarriageBonusByGrade = MoveTemp(ByGrade);
		};
		switch (Record.SpecialItemGroup)
		{
		case 10000: Unique.ExperiencePercent = 50; break;
		case 10002: Unique.ItemDropPercent = 100; break;
		case 10009: Unique.bImprovesFishing = true; break;
		case 10010: Unique.PartyExperiencePercent = 30; break;
		case 10021: Unique.bEnlargesStorage = true; break;
		case 10024: Unique.YangPercent = 100; break;
		case 10025: Unique.bUnderstandsEveryLanguage = true; break;
		default: break;
		}
		FString Effect = Record.EquipEffect;
		switch (Record.Definition.Vnum)
		{
		case 70004: Unique.ExperiencePercent = 20; break;
		case 70005: Unique.ExperiencePercent = 50; break;
		case 70048: Unique.bHidesKarmaTitle = true; break;
		case 70049: Unique.bLostInsteadOfEquipment = true; break;
		case 70050: Unique.KarmaTimeRecoveryPercent = 100; break;
		case 70051: Unique.KarmaKillRecoveryPercent = 100; break;
		case 76011: Unique.PartyExperiencePercent = 30; break;
		// marriage.cpp::g_ItemBonus.
		case 71069: SetMarriageBonus(EMT2MarriageBonus::PenetratingChance, {4, 5, 6, 8}); break;
		case 71070: SetMarriageBonus(EMT2MarriageBonus::Experience, {10, 12, 15, 20}); break;
		case 71071: SetMarriageBonus(EMT2MarriageBonus::CriticalChance, {4, 5, 6, 8}); break;
		case 71072: SetMarriageBonus(EMT2MarriageBonus::DamageTaken, {-4, -5, -6, -8}); break;
		case 71073: SetMarriageBonus(EMT2MarriageBonus::Attack, {20, 25, 30, 40}); break;
		case 71074: SetMarriageBonus(EMT2MarriageBonus::Defense, {12, 16, 20, 30}); break;
		case 72010: case 72011: case 72012: Unique.bLovebirdFeather = true; break;
		// The original server knows only the first two, although the others are described and grouped alike.
		case 71011: case 71033: case 72028: case 72029: case 72030: Unique.bAllowsEmotions = true; break;
		// The original client owns these four effects.
		case 71135: Effect = TEXT("buff_item1"); break;
		case 71136: Effect = TEXT("buff_item2"); break;
		case 71143: Effect = TEXT("buff_item3"); break;
		case 71145: Effect = TEXT("buff_item4"); break;
		default: break;
		}
		const FString Asset = TEXT("PS_") + Effect;
		Unique.EquipEffect = Effect.IsEmpty() ? nullptr : TSoftObjectPtr<UParticleSystem>(FSoftObjectPath(
			UMT2PathSettings::Format(TEXT("EtcEffectTemplate"), TEXT("%s%s%s"), TEXT("buff"), Asset, Asset)));
	}

	TMap<int32, FParsedLootCrateGroup> LoadSpecialItemGroups(
		const FString& SourceRoot, const TMap<FString, int32>& ItemVnumsByName,
		TArray<FString>& Warnings)
	{
		FString Path;
		FString Content;
		if (!LoadSpecialItemGroupFile(SourceRoot, Path, Content))
		{
			Warnings.Add(TEXT("special_item_group.txt was not found; loot-crate rewards were not configured."));
			return {};
		}

		const FString LegacyGoldName =
			TEXT("\u00B5\u00B7\u00B2\u00D9\u00B7\u00AF\u00B9\u00CC");
		const FString KoreanGoldName = TEXT("\uB3C8\uAFB8\uB7EC\uBBF8");
		const FString LegacyExperienceName =
			TEXT("\u00B0\u00E6\u00C7\u00E8\u00C4\u00A1");
		const FString KoreanExperienceName = TEXT("\uACBD\uD5D8\uCE58");
		TMap<int32, FParsedLootCrateGroup> Result;
		FParsedLootCrateGroup Current;
		int32 CurrentVnum = 0;
		auto Commit = [&]()
		{
			if (CurrentVnum > 0 && !Current.Rewards.IsEmpty())
			{
				Result.Add(CurrentVnum, MoveTemp(Current));
			}
			Current = FParsedLootCrateGroup();
			CurrentVnum = 0;
		};

		TArray<FString> Lines;
		Content.ParseIntoArrayLines(Lines, false);
		const TMap<int32, FMT2MetinSpawnGroup> MobGroups = FMT2MobImporter::LoadSpawnGroupTable(SourceRoot);
		int32 UnsupportedSpecialRows = 0;
		for (FString Line : Lines)
		{
			Line.TrimStartAndEndInline();
			if (Line.IsEmpty() || Line.StartsWith(TEXT("#")) || Line.StartsWith(TEXT("Group")))
			{
				continue;
			}
			if (Line == TEXT("{"))
			{
				Commit();
				continue;
			}
			if (Line == TEXT("}"))
			{
				Commit();
				continue;
			}
			TArray<FString> Tokens;
			Line.ParseIntoArrayWS(Tokens);
			if (Tokens.Num() < 2)
			{
				continue;
			}
			if (Tokens[0].Equals(TEXT("Vnum"), ESearchCase::IgnoreCase))
			{
				CurrentVnum = FCString::Atoi(*Tokens[1]);
				continue;
			}
			if (Tokens[0].Equals(TEXT("Type"), ESearchCase::IgnoreCase))
			{
				Current.bIndependentRolls = Tokens[1].Equals(TEXT("pct"), ESearchCase::IgnoreCase);
				continue;
			}
			if (!Tokens[0].IsNumeric() || Tokens.Num() < 4)
			{
				continue;
			}

			EMT2LootCrateRewardKind RewardKind = EMT2LootCrateRewardKind::Item;
			int32 RewardVnum = 0;
			TArray<int32> MobVnums;
			if (Tokens[1].IsNumeric())
			{
				RewardVnum = FCString::Atoi(*Tokens[1]);
			}
			else if (Tokens[1].Equals(TEXT("gold"), ESearchCase::IgnoreCase) ||
				Tokens[1] == LegacyGoldName || Tokens[1] == KoreanGoldName)
			{
				RewardKind = EMT2LootCrateRewardKind::Yang;
			}
			else if (Tokens[1].Equals(TEXT("exp"), ESearchCase::IgnoreCase) ||
				Tokens[1] == LegacyExperienceName || Tokens[1] == KoreanExperienceName)
			{
				RewardKind = EMT2LootCrateRewardKind::Experience;
			}
			else if (const int32* NamedVnum = ItemVnumsByName.Find(Tokens[1].ToLower()))
			{
				RewardVnum = *NamedVnum;
			}
			else
			{
				const FString SpecialName = Tokens[1].ToLower();
				if (SpecialName == TEXT("mob"))
				{
					MobVnums.Add(FCString::Atoi(*Tokens[2]));
				}
				else if (SpecialName == TEXT("group"))
				{
					if (const FMT2MetinSpawnGroup* MobGroup = MobGroups.Find(FCString::Atoi(*Tokens[2])))
					{
						for (const FMT2MetinSpawnEntry& Member : MobGroup->Entries)
						{
							for (int32 Copy = 0; Copy < Member.Count; ++Copy) MobVnums.Add(Member.MobVnum);
						}
					}
					else
					{
						Warnings.Add(FString::Printf(TEXT("%d: mob group %s was not found."), CurrentVnum, *Tokens[2]));
						continue;
					}
				}
				else if (SpecialName == TEXT("slow") || SpecialName == TEXT("drain_hp") ||
					SpecialName == TEXT("poison"))
				{
					++UnsupportedSpecialRows;
					continue;
				}
				if (MobVnums.IsEmpty())
				{
					Warnings.Add(FString::Printf(TEXT("%d: reward '%s' matches no item; row skipped."), CurrentVnum, *Tokens[1]));
					continue;
				}
				RewardKind = EMT2LootCrateRewardKind::Mobs;
			}

			FMT2ImportedLootCrateReward& Reward = Current.Rewards.AddDefaulted_GetRef();
			Reward.Kind = RewardKind;
			Reward.Vnum = RewardVnum;
			Reward.Count = RewardKind == EMT2LootCrateRewardKind::Mobs
				? 1 : FMath::Max<int64>(FCString::Atoi64(*Tokens[2]), 1);
			Reward.MobVnums = MoveTemp(MobVnums);
			Reward.Weight = FMath::Max(FCString::Atoi(*Tokens[3]), 0);
			Reward.RarePercent = Tokens.Num() > 4
				? FMath::Clamp(FCString::Atoi(*Tokens[4]), 0, 100) : 0;
		}
		Commit();
		Warnings.Add(FString::Printf(
			TEXT("Loaded %d loot-crate reward groups from %s."),
			Result.Num(), *Path));
		if (UnsupportedSpecialRows > 0)
		{
			Warnings.Add(FString::Printf(
				TEXT("Skipped %d unsupported special_item_group outcomes (status effects)."),
				UnsupportedSpecialRows));
		}
		return Result;
	}

	TArray<FString> ParseSqlTupleFields(const FString& Line)
	{
		TArray<FString> Fields;
		int32 Start = INDEX_NONE;
		int32 End = INDEX_NONE;
		if (!Line.FindChar(TEXT('('), Start) || !Line.FindLastChar(TEXT(')'), End) || End <= Start)
		{
			return Fields;
		}
		FString Field;
		bool bInQuote = false;
		for (int32 Index = Start + 1; Index < End; ++Index)
		{
			const TCHAR Character = Line[Index];
			if (Character == TEXT('\\') && bInQuote && Index + 1 < End)
			{
				Field.AppendChar(Line[++Index]);
			}
			else if (Character == TEXT('\''))
			{
				bInQuote = !bInQuote;
				Field.AppendChar(Character);
			}
			else if (Character == TEXT(',') && !bInQuote)
			{
				Fields.Add(Field.TrimStartAndEnd());
				Field.Reset();
			}
			else
			{
				Field.AppendChar(Character);
			}
		}
		Fields.Add(Field.TrimStartAndEnd());
		return Fields;
	}

	TMap<int32, int32> LoadServerAddonTypes(const FString& SourceRoot, TArray<FString>& Warnings)
	{
		TMap<int32, int32> Result;
		const FString DatabaseDumpPath = SourceRoot / UMT2PathSettings::Path(TEXT("Part_db"));
		FString Content;
		if (!FFileHelper::LoadFileToString(Content, *DatabaseDumpPath))
		{
			Warnings.Add(TEXT("db.sql was not found; item addon_type values remain designer-configurable."));
			return Result;
		}
		TArray<FString> Lines;
		Content.ParseIntoArrayLines(Lines, false);
		bool bReadingItemProto = false;
		for (const FString& Line : Lines)
		{
			if (Line.Contains(TEXT("REPLACE INTO `item_proto`")))
			{
				bReadingItemProto = true;
				continue;
			}
			if (bReadingItemProto && Line.Contains(TEXT("ALTER TABLE `item_proto` ENABLE KEYS")))
			{
				bReadingItemProto = false;
				continue;
			}
			if (!bReadingItemProto || !Line.TrimStart().StartsWith(TEXT("(")))
			{
				continue;
			}
			const TArray<FString> Fields = ParseSqlTupleFields(Line);
			// db.sql item_proto schema: vnum is field 0 and addon_type is field 38.
			if (Fields.Num() > 38)
			{
				Result.Add(FCString::Atoi(*Fields[0]), FCString::Atoi(*Fields[38]));
			}
		}
		return Result;
	}

	FString ReadQuotedValue(const FString& Line)
	{
		int32 FirstQuote = INDEX_NONE;
		int32 LastQuote = INDEX_NONE;
		if (Line.FindChar(TEXT('"'), FirstQuote) && Line.FindLastChar(TEXT('"'), LastQuote) && LastQuote > FirstQuote)
		{
			return Line.Mid(FirstQuote + 1, LastQuote - FirstQuote - 1);
		}
		return FString();
	}

	FString ResolveImportedAssetContentPath(const FString& BaseDirectory, const FString& AssetPath)
	{
		FString ContentPath = AssetPath;
		ContentPath.ReplaceInline(TEXT("\\"), TEXT("/"));
		if (!ContentPath.Contains(TEXT(":")) && !BaseDirectory.IsEmpty())
		{
			ContentPath = BaseDirectory / ContentPath;
		}
		ContentPath.ReplaceInline(TEXT("\\"), TEXT("/"));
		FPaths::CollapseRelativeDirectories(ContentPath);
		if (ContentPath.Len() > 2 && ContentPath[1] == TEXT(':'))
		{
			ContentPath.RightChopInline(3);
		}
		while (ContentPath.StartsWith(TEXT("/")))
		{
			ContentPath.RightChopInline(1);
		}
		return ContentPath;
	}

	FString ResolveImportedSkeletalMeshPath(
		const FString& DestinationRoot,
		const FString& BaseDirectory,
		const FString& ModelPath)
	{
		const FString ContentPath = ResolveImportedAssetContentPath(BaseDirectory, ModelPath);

		FMT2AssetRecord Record;
		Record.ContentPath = ContentPath;
		const FString BasePackagePath = FMT2AssetScanner::BuildContentPackagePath(DestinationRoot, Record);
		const FString BaseName = FMT2AssetScanner::SanitizePackagePathSegment(FPaths::GetBaseFilename(ContentPath));
		const FString AssetName = TEXT("SK_") + BaseName;
		const TArray<FString> Candidates = {
			BasePackagePath / AssetName + TEXT(".") + AssetName,
			BasePackagePath / UMT2PathSettings::Path(TEXT("Part_SkeletalMeshes")) / AssetName + TEXT(".") + AssetName,
			BasePackagePath / BaseName / UMT2PathSettings::Path(TEXT("Part_SkeletalMeshes")) / AssetName + TEXT(".") + AssetName
		};
		for (const FString& Candidate : Candidates)
		{
			if (FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(Candidate)))
			{
				return Candidate;
			}
		}
		return FString();
	}

	FString BuildImportedTextureObjectPath(
		const FString& DestinationRoot,
		const FString& BaseDirectory,
		const FString& TexturePath)
	{
		FMT2AssetRecord Record;
		Record.Kind = EMT2AssetKind::Texture;
		Record.ContentPath = ResolveImportedAssetContentPath(BaseDirectory, TexturePath);
		return FMT2AssetScanner::BuildContentObjectPath(DestinationRoot, Record);
	}

	void LoadArmorShapeFile(
		const FString& FilePath,
		const FString& DestinationRoot,
		uint8 Race,
		uint8 Sex,
		TMap<int32, TArray<FMT2ItemArmorVisualDefinition>>& OutVisuals,
		TArray<FString>& OutWarnings)
	{
		FString Text;
		if (!FFileHelper::LoadFileToString(Text, *FilePath))
		{
			OutWarnings.Add(FString::Printf(TEXT("Could not read armor shape table: %s"), *FilePath));
			return;
		}

		TArray<FString> Lines;
		Text.ParseIntoArrayLines(Lines, true);
		FString BaseModelPath;
		FString ShapePath;
		bool bInShapeData = false;
		struct FPendingShape
		{
			int32 ShapeIndex = INDEX_NONE;
			FString BaseDirectory;
			FString Model;
			FString SourceSkins[2];
			FString TargetSkins[2];
		};
		FPendingShape Pending;
		auto FlushPendingShape = [&]()
		{
			if (Pending.ShapeIndex == INDEX_NONE || Pending.Model.IsEmpty())
			{
				Pending = FPendingShape();
				return;
			}

			const FString MeshPath = ResolveImportedSkeletalMeshPath(
				DestinationRoot, Pending.BaseDirectory, Pending.Model);
			if (!MeshPath.IsEmpty())
			{
				FMT2ItemArmorVisualDefinition& Visual =
					OutVisuals.FindOrAdd(Pending.ShapeIndex).AddDefaulted_GetRef();
				Visual.Race = static_cast<EMT2CharacterRace>(Race);
				Visual.Sex = static_cast<EMT2CharacterSex>(Sex);
				Visual.MeshObjectPath = MeshPath;
				for (int32 SkinIndex = 0; SkinIndex < UE_ARRAY_COUNT(Pending.SourceSkins); ++SkinIndex)
				{
					if (!Pending.SourceSkins[SkinIndex].IsEmpty() &&
						!Pending.TargetSkins[SkinIndex].IsEmpty())
					{
						FMT2ItemArmorMaterialOverrideDefinition& Override =
							Visual.MaterialOverrides.AddDefaulted_GetRef();
						Override.SourceTextureObjectPath = BuildImportedTextureObjectPath(
							DestinationRoot, Pending.BaseDirectory, Pending.SourceSkins[SkinIndex]);
						Override.TargetTextureObjectPath = BuildImportedTextureObjectPath(
							DestinationRoot, Pending.BaseDirectory, Pending.TargetSkins[SkinIndex]);
					}
				}
			}
			Pending = FPendingShape();
		};
		for (FString Line : Lines)
		{
			Line.TrimStartAndEndInline();
			if (Line.StartsWith(TEXT("BaseModelFileName"), ESearchCase::IgnoreCase))
			{
				BaseModelPath = ReadQuotedValue(Line);
				BaseModelPath.ReplaceInline(TEXT("\\"), TEXT("/"));
				ShapePath = FPaths::GetPath(BaseModelPath);
			}
			else if (Line.Equals(TEXT("Group ShapeData"), ESearchCase::IgnoreCase))
			{
				bInShapeData = true;
			}
			else if (bInShapeData && Line.StartsWith(TEXT("PathName"), ESearchCase::IgnoreCase))
			{
				const FString Path = ReadQuotedValue(Line);
				if (!Path.IsEmpty())
				{
					ShapePath = Path;
					ShapePath.ReplaceInline(TEXT("\\"), TEXT("/"));
				}
			}
			else if (bInShapeData && Line.StartsWith(TEXT("SpecialPath"), ESearchCase::IgnoreCase))
			{
				const FString Path = ReadQuotedValue(Line);
				if (!Path.IsEmpty())
				{
					// CRaceData::LoadRaceData keeps SpecialPath as the active path for following
					// shape groups until another SpecialPath replaces it.
					ShapePath = Path;
					ShapePath.ReplaceInline(TEXT("\\"), TEXT("/"));
				}
			}
			else if (bInShapeData && Line.StartsWith(TEXT("ShapeIndex"), ESearchCase::IgnoreCase))
			{
				FlushPendingShape();
				TArray<FString> Tokens;
				Line.ParseIntoArrayWS(Tokens);
				Pending.ShapeIndex = Tokens.Num() > 1 ? FCString::Atoi(*Tokens.Last()) : INDEX_NONE;
				Pending.BaseDirectory = ShapePath;
			}
			else if (bInShapeData && Pending.ShapeIndex != INDEX_NONE &&
				Line.StartsWith(TEXT("Model"), ESearchCase::IgnoreCase))
			{
				Pending.Model = ReadQuotedValue(Line);
			}
			else if (bInShapeData && Pending.ShapeIndex != INDEX_NONE &&
				Line.StartsWith(TEXT("SourceSkin2"), ESearchCase::IgnoreCase))
			{
				Pending.SourceSkins[1] = ReadQuotedValue(Line);
			}
			else if (bInShapeData && Pending.ShapeIndex != INDEX_NONE &&
				Line.StartsWith(TEXT("TargetSkin2"), ESearchCase::IgnoreCase))
			{
				Pending.TargetSkins[1] = ReadQuotedValue(Line);
			}
			else if (bInShapeData && Pending.ShapeIndex != INDEX_NONE &&
				Line.StartsWith(TEXT("SourceSkin"), ESearchCase::IgnoreCase))
			{
				Pending.SourceSkins[0] = ReadQuotedValue(Line);
			}
			else if (bInShapeData && Pending.ShapeIndex != INDEX_NONE &&
				Line.StartsWith(TEXT("TargetSkin"), ESearchCase::IgnoreCase))
			{
				Pending.TargetSkins[0] = ReadQuotedValue(Line);
			}
		}
		FlushPendingShape();
	}

	TMap<int32, TArray<FMT2ItemArmorVisualDefinition>> LoadArmorShapeVisuals(
		const FString& SourceRoot,
		const FString& DestinationRoot,
		TArray<FString>& OutWarnings)
	{
		struct FShapeFile { const TCHAR* Name; uint8 Race; uint8 Sex; };
		static const FShapeFile ShapeFiles[] = {
			{TEXT("warrior_m.msm"), 0, 0}, {TEXT("warrior_w.msm"), 0, 1},
			{TEXT("assassin_m.msm"), 1, 0}, {TEXT("assassin_w.msm"), 1, 1},
			{TEXT("sura_m.msm"), 2, 0}, {TEXT("sura_w.msm"), 2, 1},
			{TEXT("shaman_m.msm"), 3, 0}, {TEXT("shaman_w.msm"), 3, 1}
		};
		TMap<int32, TArray<FMT2ItemArmorVisualDefinition>> Result;
		for (const FShapeFile& ShapeFile : ShapeFiles)
		{
			LoadArmorShapeFile(
				SourceRoot / ShapeFile.Name,
				DestinationRoot,
				ShapeFile.Race,
				ShapeFile.Sex,
				Result,
				OutWarnings);
		}
		return Result;
	}

	void LoadHairShapeFile(
		const FString& FilePath,
		const FString& DestinationRoot,
		uint8 Race,
		uint8 Sex,
		TMap<int32, TArray<FMT2ItemHairVisualDefinition>>& OutVisuals,
		TArray<FString>& OutWarnings)
	{
		FString Text;
		if (!FFileHelper::LoadFileToString(Text, *FilePath))
		{
			OutWarnings.Add(FString::Printf(TEXT("Could not read hair shape table: %s"), *FilePath));
			return;
		}

		FString HairPath;
		bool bInHairData = false;
		int32 HairDepth = 0;
		int32 HairIndex = INDEX_NONE;
		FString Model;
		FString TargetSkin;
		auto Flush = [&]()
		{
			if (HairIndex != INDEX_NONE && !Model.IsEmpty())
			{
				const FString MeshPath = ResolveImportedSkeletalMeshPath(
					DestinationRoot, HairPath, Model);
				if (!MeshPath.IsEmpty())
				{
					FMT2ItemHairVisualDefinition& Visual =
						OutVisuals.FindOrAdd(HairIndex).AddDefaulted_GetRef();
					Visual.Race = static_cast<EMT2CharacterRace>(Race);
					Visual.Sex = static_cast<EMT2CharacterSex>(Sex);
					Visual.MeshObjectPath = MeshPath;
					Visual.TextureObjectPath = BuildImportedTextureObjectPath(
						DestinationRoot, HairPath, TargetSkin);
				}
			}
			HairIndex = INDEX_NONE;
			Model.Reset();
			TargetSkin.Reset();
		};

		TArray<FString> Lines;
		Text.ParseIntoArrayLines(Lines, true);
		for (FString Line : Lines)
		{
			Line.TrimStartAndEndInline();
			if (bInHairData && Line == TEXT("{")) { ++HairDepth; continue; }
			if (bInHairData && Line == TEXT("}"))
			{
				if (--HairDepth == 0) { Flush(); bInHairData = false; }
				continue;
			}
			if (Line.Equals(TEXT("Group HairData"), ESearchCase::IgnoreCase))
			{
				bInHairData = true;
			}
			else if (bInHairData && Line.StartsWith(TEXT("PathName"), ESearchCase::IgnoreCase))
			{
				HairPath = ReadQuotedValue(Line);
				HairPath.ReplaceInline(TEXT("\\"), TEXT("/"));
			}
			else if (bInHairData && Line.StartsWith(TEXT("HairIndex"), ESearchCase::IgnoreCase))
			{
				Flush();
				TArray<FString> Tokens;
				Line.ParseIntoArrayWS(Tokens);
				HairIndex = Tokens.Num() > 1 ? FCString::Atoi(*Tokens.Last()) : INDEX_NONE;
			}
			else if (bInHairData && HairIndex != INDEX_NONE &&
				Line.StartsWith(TEXT("Model"), ESearchCase::IgnoreCase))
			{
				Model = ReadQuotedValue(Line);
			}
			else if (bInHairData && HairIndex != INDEX_NONE &&
				Line.StartsWith(TEXT("TargetSkin"), ESearchCase::IgnoreCase))
			{
				TargetSkin = ReadQuotedValue(Line);
			}
		}
		Flush();
	}

	TMap<int32, TArray<FMT2ItemHairVisualDefinition>> LoadHairShapeVisuals(
		const FString& SourceRoot,
		const FString& DestinationRoot,
		TArray<FString>& OutWarnings)
	{
		struct FHairFile { const TCHAR* Name; uint8 Race; uint8 Sex; };
		static const FHairFile HairFiles[] = {
			{TEXT("warrior_m.msm"), 0, 0}, {TEXT("warrior_w.msm"), 0, 1},
			{TEXT("assassin_m.msm"), 1, 0}, {TEXT("assassin_w.msm"), 1, 1},
			{TEXT("sura_m.msm"), 2, 0}, {TEXT("sura_w.msm"), 2, 1},
			{TEXT("shaman_m.msm"), 3, 0}, {TEXT("shaman_w.msm"), 3, 1}
		};
		TMap<int32, TArray<FMT2ItemHairVisualDefinition>> Result;
		for (const FHairFile& HairFile : HairFiles)
		{
			LoadHairShapeFile(
				SourceRoot / HairFile.Name, DestinationRoot,
				HairFile.Race, HairFile.Sex, Result, OutWarnings);
		}
		return Result;
	}

	FString NormalizeItemDestinationRoot(const FString& DestinationRoot)
	{
		FString Result = DestinationRoot.IsEmpty() ? UMT2PathSettings::Path(TEXT("ImportDestinationRoot")) : DestinationRoot;
		Result.ReplaceInline(TEXT("\\"), TEXT("/"));
		while (Result.EndsWith(TEXT("/")))
		{
			Result.LeftChopInline(1);
		}
		return Result;
	}

	int32 FindArmorMaterialSlot(
		USkeletalMesh* Mesh,
		const FString& SourceTextureObjectPath)
	{
		if (!Mesh)
		{
			return INDEX_NONE;
		}

		UTexture2D* SourceTexture = LoadObject<UTexture2D>(nullptr, *SourceTextureObjectPath);
		FString SourceStem = FPackageName::ObjectPathToObjectName(SourceTextureObjectPath);
		SourceStem.RemoveFromStart(TEXT("T_"), ESearchCase::IgnoreCase);
		const TArray<FSkeletalMaterial>& Materials = Mesh->GetMaterials();
		for (int32 SlotIndex = 0; SlotIndex < Materials.Num(); ++SlotIndex)
		{
			UMaterialInterface* Material = Materials[SlotIndex].MaterialInterface;
			if (!Material)
			{
				continue;
			}

			UTexture* DiffuseTexture = nullptr;
			if (SourceTexture && Material->GetTextureParameterValue(
				FHashedMaterialParameterInfo(TEXT("Diffuse")), DiffuseTexture) &&
				DiffuseTexture == SourceTexture)
			{
				return SlotIndex;
			}

			if (!SourceStem.IsEmpty() &&
				(Material->GetName().Contains(SourceStem, ESearchCase::IgnoreCase) ||
				 Materials[SlotIndex].MaterialSlotName.ToString().Contains(SourceStem, ESearchCase::IgnoreCase) ||
				 Materials[SlotIndex].ImportedMaterialSlotName.ToString().Contains(SourceStem, ESearchCase::IgnoreCase)))
			{
				return SlotIndex;
			}
		}
		return INDEX_NONE;
	}

	UMaterialInstanceConstant* CreateArmorMaterialOverride(
		const FString& DestinationRoot,
		UMaterialInterface* Parent,
		UTexture2D* TargetTexture,
		TArray<UPackage*>& OutPackagesToSave)
	{
		if (!Parent || !TargetTexture)
		{
			return nullptr;
		}

		FString TextureStem = TargetTexture->GetName();
		TextureStem.RemoveFromStart(TEXT("T_"), ESearchCase::IgnoreCase);
		TextureStem = FMT2AssetScanner::SanitizePackagePathSegment(TextureStem);
		const FString Identity = Parent->GetPathName() + TEXT("|") + TargetTexture->GetPathName();
		const FString AssetName = FString::Printf(
			TEXT("MI_Armor_%s_%08x"), *TextureStem, FCrc::StrCrc32(*Identity));
		const FString PackageName = NormalizeItemDestinationRoot(DestinationRoot) /
			TEXT("Materials/ArmorOverrides") / AssetName;
		const FString ObjectPath = PackageName + TEXT(".") + AssetName;

		UMaterialInstanceConstant* Instance = LoadObject<UMaterialInstanceConstant>(nullptr, *ObjectPath);
		const bool bCreated = Instance == nullptr;
		UPackage* Package = bCreated ? CreatePackage(*PackageName) : Instance->GetOutermost();
		if (bCreated)
		{
			Instance = NewObject<UMaterialInstanceConstant>(
				Package, *AssetName, RF_Public | RF_Standalone | RF_Transactional);
		}
		if (!Instance || !Package)
		{
			return nullptr;
		}

		Instance->Modify();
		Instance->SetParentEditorOnly(Parent);
		Instance->SetTextureParameterValueEditorOnly(FMaterialParameterInfo(TEXT("Diffuse")), TargetTexture);
		Instance->PostEditChange();
		Package->MarkPackageDirty();
		if (bCreated)
		{
			FAssetRegistryModule::AssetCreated(Instance);
		}
		OutPackagesToSave.AddUnique(Package);
		return Instance;
	}

	void PopulateArmorMaterialOverrides(
		const FString& DestinationRoot,
		const FMT2ItemArmorVisualDefinition& DefinitionVisual,
		FMT2ArmorMeshVariant& Variant,
		TArray<UPackage*>& OutPackagesToSave)
	{
		USkeletalMesh* Mesh = LoadObject<USkeletalMesh>(nullptr, *DefinitionVisual.MeshObjectPath);
		if (!Mesh)
		{
			return;
		}

		for (const FMT2ItemArmorMaterialOverrideDefinition& DefinitionOverride : DefinitionVisual.MaterialOverrides)
		{
			if (DefinitionOverride.SourceTextureObjectPath.IsEmpty() ||
				DefinitionOverride.TargetTextureObjectPath.IsEmpty() ||
				DefinitionOverride.SourceTextureObjectPath.Equals(
					DefinitionOverride.TargetTextureObjectPath, ESearchCase::IgnoreCase))
			{
				continue;
			}

			const int32 MaterialSlotIndex = FindArmorMaterialSlot(
				Mesh, DefinitionOverride.SourceTextureObjectPath);
			if (!Mesh->GetMaterials().IsValidIndex(MaterialSlotIndex))
			{
				UE_LOG(LogTemp, Warning,
					TEXT("[MT2ItemImporter] Could not match armor source skin %s on %s."),
					*DefinitionOverride.SourceTextureObjectPath, *DefinitionVisual.MeshObjectPath);
				continue;
			}

			UTexture2D* TargetTexture = LoadObject<UTexture2D>(
				nullptr, *DefinitionOverride.TargetTextureObjectPath);
			UMaterialInterface* Parent = Mesh->GetMaterials()[MaterialSlotIndex].MaterialInterface;
			UMaterialInstanceConstant* OverrideMaterial = CreateArmorMaterialOverride(
				DestinationRoot, Parent, TargetTexture, OutPackagesToSave);
			if (!OverrideMaterial)
			{
				UE_LOG(LogTemp, Warning,
					TEXT("[MT2ItemImporter] Could not create armor material override %s for %s."),
					*DefinitionOverride.TargetTextureObjectPath, *DefinitionVisual.MeshObjectPath);
				continue;
			}

			FMT2ArmorMaterialOverride& Override = Variant.MaterialOverrides.AddDefaulted_GetRef();
			Override.MaterialSlotIndex = MaterialSlotIndex;
			Override.Material = OverrideMaterial;
		}
	}

	void PopulateBodyVariants(
		const FString& DestinationRoot,
		const TArray<FMT2ItemArmorVisualDefinition>& Visuals,
		TArray<FMT2ArmorMeshVariant>& OutVariants,
		TArray<UPackage*>& OutPackagesToSave)
	{
		OutVariants.Reset();
		for (const FMT2ItemArmorVisualDefinition& DefinitionVisual : Visuals)
		{
			FMT2ArmorMeshVariant& Variant = OutVariants.AddDefaulted_GetRef();
			Variant.Race = static_cast<EMT2CharacterRace>(DefinitionVisual.Race);
			Variant.Sex = static_cast<EMT2CharacterSex>(DefinitionVisual.Sex);
			Variant.Mesh = TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(DefinitionVisual.MeshObjectPath));
			PopulateArmorMaterialOverrides(DestinationRoot, DefinitionVisual, Variant, OutPackagesToSave);
		}
	}

	struct FItemListEntry
	{
		FString IconObjectPath;
		FString WorldMeshObjectPath;
	};

	// item_list.txt: Vnum <TAB> Category <TAB> IconRelativePath <TAB> ModelRelativePath(optional).
	// Icons and weapon meshes are already imported at /Game/ymir_work/icon/item/T_<stem> and
	// /Game/ymir_work/item/weapon/SM_<stem>, so the source file's own basename is the asset stem.
	bool LoadItemList(const FString& FilePath, TMap<int32, FItemListEntry>& OutEntries)
	{
		FString Text;
		if (!FFileHelper::LoadFileToString(Text, *FilePath))
		{
			return false;
		}
		TArray<FString> Lines;
		Text.ParseIntoArrayLines(Lines, true);
		for (const FString& Line : Lines)
		{
			TArray<FString> Tokens;
			Line.ParseIntoArray(Tokens, TEXT("\t"), false);
			if (Tokens.Num() < 3)
			{
				continue;
			}
			const int32 Vnum = FCString::Atoi(*Tokens[0]);
			if (Vnum == 0)
			{
				continue;
			}
			FItemListEntry Entry;
			const FString IconStem = FPaths::GetBaseFilename(Tokens[2]);
			if (!IconStem.IsEmpty())
			{
				Entry.IconObjectPath = UMT2PathSettings::Format(TEXT("ymir_work_icon_item_T_Name"), TEXT("%s%s"), *IconStem, *IconStem);
			}
			if (Tokens.Num() >= 4 && Tokens[3].Contains(TEXT("item/weapon")))
			{
				const FString MeshStem = FPaths::GetBaseFilename(Tokens[3]);
				if (!MeshStem.IsEmpty())
				{
					Entry.WorldMeshObjectPath = UMT2PathSettings::Format(TEXT("ymir_work_item_weapon_SM_Name"), TEXT("%s%s"), *MeshStem, *MeshStem);
				}
			}
			else if (Tokens.Num() >= 4 && Tokens[3].Contains(TEXT("item/etc")))
			{
				const FString MeshStem = FPaths::GetBaseFilename(Tokens[3]);
				if (!MeshStem.IsEmpty())
				{
					Entry.WorldMeshObjectPath = UMT2PathSettings::Format(TEXT("ymir_work_item_etc_SM_Name"), TEXT("%s%s"), *MeshStem, *MeshStem);
				}
			}
			OutEntries.Add(Vnum, Entry);
		}
		return true;
	}

	UClass* ResolveTemplateClass(EMT2ItemType ItemType, int32 LegacySubtype)
	{
		return ResolveMT2ItemTemplateClass(ItemType, LegacySubtype);
	}

	UClass* ResolveContentBonusParentClass(const FMT2ItemDefinition& Definition)
	{
		if (Definition.ItemType != EMT2ItemType::Use) return nullptr;
		if (Definition.SubType.Use == EMT2UseSubType::AbilityUp && Definition.Vnum > 50800 && Definition.Vnum <= 50820)
			return UMT2ItemUseDewTemplate::StaticClass();
		// Source IDs are decoded only during import; gameplay dispatches through the class.
		if (Definition.SubType.Use == EMT2UseSubType::ChangeAttribute && Definition.Vnum == 76014)
			return UMT2ItemLevelChestBonusRerollTemplate::StaticClass();
		if (Definition.SubType.Use == EMT2UseSubType::AddAttribute &&
			(Definition.Vnum == 71152 || Definition.Vnum == 76024))
			return UMT2ItemBeginnerBonusAdditionTemplate::StaticClass();
		if (Definition.SubType.Use == EMT2UseSubType::ChangeAttribute &&
			(Definition.Vnum == 71151 || Definition.Vnum == 76023))
			return UMT2ItemBeginnerBonusRerollTemplate::StaticClass();
		return nullptr;
	}

	UClass* ResolveConfiguredRareBonusParentClass(
		const FMT2ItemDefinition& Definition, bool& bOutConfigurationError)
	{
		bOutConfigurationError = false;
		if (Definition.ItemType != EMT2ItemType::Use ||
			Definition.SubType.ToLegacy() != static_cast<int32>(EMT2UseSubType::Special))
		{
			return nullptr;
		}

		struct FConfiguredRareBonusItem
		{
			const TSoftClassPtr<UMT2ItemTemplate>& ItemTemplate;
			UClass* BehaviorClass;
			const TCHAR* SettingName;
		};
		const UMT2GameplaySettings& Settings = UMT2GameplaySettings::Get();
		const FConfiguredRareBonusItem ConfiguredItems[] = {
			{Settings.RareBonusAdditionItemTemplate, UMT2ItemUseAddRareBonusTemplate::StaticClass(),
				TEXT("RareBonusAdditionItemTemplate")},
			{Settings.RareBonusRerollItemTemplate, UMT2ItemUseChangeRareBonusesTemplate::StaticClass(),
				TEXT("RareBonusRerollItemTemplate")}
		};

		UClass* MatchedBehaviorClass = nullptr;
		for (const FConfiguredRareBonusItem& ConfiguredItem : ConfiguredItems)
		{
			if (ConfiguredItem.ItemTemplate.IsNull())
			{
				continue;
			}

			UClass* ItemClass = ConfiguredItem.ItemTemplate.LoadSynchronous();
			const UMT2ItemTemplate* ItemDefaults = ItemClass
				? ItemClass->GetDefaultObject<UMT2ItemTemplate>() : nullptr;
			if (!ItemDefaults)
			{
				UE_LOG(LogTemp, Error, TEXT("Configured item class %s for %s could not be loaded."),
					*ConfiguredItem.ItemTemplate.ToString(), ConfiguredItem.SettingName);
				bOutConfigurationError = true;
				return nullptr;
			}

			const int64 FirstVnum = ItemDefaults->Vnum;
			const int64 LastVnum = FirstVnum + FMath::Max(ItemDefaults->VnumRange, 0);
			if (Definition.Vnum < FirstVnum || Definition.Vnum > LastVnum)
			{
				continue;
			}

			if (MatchedBehaviorClass)
			{
				UE_LOG(LogTemp, Error, TEXT("Item %d matches more than one configured rare-bonus item class."),
					Definition.Vnum);
				bOutConfigurationError = true;
				return nullptr;
			}
			MatchedBehaviorClass = ConfiguredItem.BehaviorClass;
		}

		return MatchedBehaviorClass;
	}

	// Skills, limits and value slots are fixed per item ID in legacy char_item.cpp.
	void PopulateTrainingBook(
		const FString& DestinationRoot, const FMT2ItemDefinition& Definition, UMT2SkillTrainingBookItemTemplate& Book)
	{
		auto Value = [&Definition](int32 Index)
		{
			return Definition.Values.IsValidIndex(Index) ? FMath::Max(Definition.Values[Index], 0) : 0;
		};
		int32 SkillVnum = 0;
		int32 Chance = 0;
		Book.MinimumSkillLevel = 0;
		Book.SkillLevelLimit = MT2SkillLimits::MaxSkillLevel;
		Book.RequiredCharacterLevels.Reset();
		Book.NativeEmpire = EMT2Empire::None;
		switch (Definition.Vnum)
		{
		case 50301: case 50302: case 50303: // Leadership: no chance of its own, counted reads.
			SkillVnum = 121;
			Book.MinimumSkillLevel = Value(0);
			Book.SkillLevelLimit = Value(1);
			break;
		case 50304: case 50305: case 50306: // Combo
			SkillVnum = 122;
			Chance = Value(0);
			Book.SkillLevelLimit = 2;
			Book.RequiredCharacterLevels = {30, 50};
			break;
		case 50311: case 50312: case 50313: // Languages 126-128 follow the empire order.
			SkillVnum = Value(0);
			Chance = Value(1);
			Book.SkillLevelLimit = 20;
			if (SkillVnum >= 126 && SkillVnum <= 128) Book.NativeEmpire = static_cast<EMT2Empire>(SkillVnum - 125);
			break;
		case 50314: case 50315: case 50316: // Polymorph
			SkillVnum = 129;
			Book.MinimumSkillLevel = Value(0);
			Book.SkillLevelLimit = FMath::Min(Value(1), MT2SkillLimits::MaxSkillLevel);
			Chance = Value(2);
			Book.RequiredCharacterLevels = {Value(3)};
			break;
		case 50061: // Horse summoning
			SkillVnum = Value(0);
			Chance = Value(1);
			Book.SkillLevelLimit = 10;
			break;
		case 50600: // Mining; VALUE0 names another skill, which the original ignores.
			SkillVnum = 124;
			Chance = Value(1);
			break;
		default: // 50902-50904 train skill 123, absent from the legacy skill table.
			SkillVnum = 123;
			Chance = Value(1);
			break;
		}
		Book.SuccessChancePercent = FMath::Min(Chance, 100);
		const FString AssetName = FString::Printf(TEXT("DA_Skill_%05d"), SkillVnum);
		const FString PackageName = DestinationRoot / UMT2PathSettings::Path(TEXT("Relative_Skills_Definitions")) / AssetName;
		Book.TrainedSkill = FPackageName::DoesPackageExist(PackageName)
			? LoadObject<UMT2SkillDefinition>(nullptr, *(PackageName + TEXT(".") + AssetName)) : nullptr;
		if (!Book.TrainedSkill)
		{
			UE_LOG(LogTemp, Warning, TEXT("Training book %d: skill %d is not imported; the book stays unusable."), Definition.Vnum, SkillVnum);
		}
	}

	bool IsMobLureItem(int32 Vnum)
	{
		switch (Vnum)
		{
		case 39006: // Current tradeable Bravery Cape variant.
		case 70038: // Original Bravery Cape.
		case 70057: // Ramadan reward Bravery Cape.
		case 76007: // Reward-box Bravery Cape.
			return true;
		default:
			return false;
		}
	}


	UBlueprint* CreateItemBlueprint(
		const FString& DestinationRoot,
		const FMT2ItemImportRecord& Record,
		bool& bOutCreated,
		TArray<UPackage*>& OutPackagesToSave)
	{
		const FMT2ItemDefinition& Definition = Record.Definition;
		if (!Definition.SubType.IsForFamily(Definition.ItemType))
		{
			UE_LOG(LogTemp, Error, TEXT("Item %d has a subtype from a different item family; refusing to author an invalid template."),Definition.Vnum);
			return nullptr;
		}
		const FString Name = FString::Printf(TEXT("BP_Item_%05d"), Definition.Vnum);
		const FString PackageName = NormalizeItemDestinationRoot(DestinationRoot) / UMT2PathSettings::Path(TEXT("Relative_Items_Blueprints")) / Name;
		const FString ObjectPath = PackageName + TEXT(".") + Name;
		const UClass* SingleRemovalClass =
			UMT2GameplaySettings::Get().SingleMetinRemovalItemTemplate.LoadSynchronous();
		const UMT2ItemUseTemplate* SingleRemovalDefaults = SingleRemovalClass
			? SingleRemovalClass->GetDefaultObject<UMT2ItemUseTemplate>() : nullptr;
		const bool bIsConfiguredSingleRemovalItem = SingleRemovalDefaults &&
			Definition.ItemType == EMT2ItemType::Use &&
			Definition.Vnum >= SingleRemovalDefaults->Vnum &&
			static_cast<int64>(Definition.Vnum) <= static_cast<int64>(SingleRemovalDefaults->Vnum) +
				FMath::Max(SingleRemovalDefaults->VnumRange, 0);
		UClass* ResolvedTemplateClass = ResolveTemplateClass(Definition.ItemType, Definition.SubType.ToLegacy());
		if (!ResolvedTemplateClass)
		{
			UE_LOG(LogTemp, Error, TEXT("Item %d has unsupported subtype %d for type %d; raw import data is retained, template not modified."),
				Definition.Vnum, Definition.SubType.ToLegacy(), static_cast<int32>(Definition.ItemType));
			return nullptr;
		}
		bool bRareBonusOverrideConfigurationError = false;
		UClass* RareBonusBehaviorClass = ResolveConfiguredRareBonusParentClass(
			Definition, bRareBonusOverrideConfigurationError);
		if (bRareBonusOverrideConfigurationError)
		{
			return nullptr;
		}

		UClass* ContentBonusBehaviorClass = ResolveContentBonusParentClass(Definition);
		const TOptional<EMT2AutoRecoveryResource> AutoRecoveryResource = FMT2ItemImporter::ResolveLegacyAutoRecoveryResource(Definition);
		UClass* ParentClass = ContentBonusBehaviorClass
			? ContentBonusBehaviorClass
			: Definition.Vnum >= 50051 && Definition.Vnum <= 50053
			? UMT2HorseBookItemTemplate::StaticClass()
			: Definition.Vnum >= 50054 && Definition.Vnum <= 50059
			? UMT2HorseCareItemTemplate::StaticClass()
			: Record.MountVnum > 0 && Definition.ItemType == EMT2ItemType::Unique
			? UMT2ItemUniqueSpecialRideTemplate::StaticClass()
			: Record.MountVnum > 0
			? UMT2MountItemTemplate::StaticClass()
			: IsMobLureItem(Definition.Vnum)
			? UMT2MobLureItemTemplate::StaticClass()
			: Definition.ItemType == EMT2ItemType::Use &&
				Definition.SubType.ToLegacy() == static_cast<int32>(EMT2UseSubType::Detachment)
			? UMT2ItemMetinRemovalTemplate::StaticClass()
			: Definition.ItemType == EMT2ItemType::Use &&
				Definition.SubType.ToLegacy() == static_cast<int32>(EMT2UseSubType::CleanSocket)
			? UMT2ItemSocketCleanerTemplate::StaticClass()
			: bIsConfiguredSingleRemovalItem
			? UMT2ItemMetinRemovalTemplate::StaticClass()
			: RareBonusBehaviorClass
			? RareBonusBehaviorClass
			: FMT2ItemImporter::ResolveLegacyDirectUseClass(Definition)
			? FMT2ItemImporter::ResolveLegacyDirectUseClass(Definition)
			: AutoRecoveryResource.IsSet()
			? UMT2ItemAutoRecoveryTemplate::StaticClass()
			: IsRefinementScroll(Definition)
			? UMT2ItemRefinementScrollTemplate::StaticClass()
			: Definition.Vnum == 50513
			? UMT2GrandMasterTrainingItemTemplate::StaticClass()
			: Definition.Vnum == 70102
				? UMT2KarmaRecoveryItemTemplate::StaticClass()
				: ResolvedTemplateClass;

		UBlueprint* Blueprint = LoadObject<UBlueprint>(nullptr, *ObjectPath);
		const int32 RawSubtype=Definition.SubType.ToLegacy();
		if (ParentClass->IsChildOf(UMT2ItemUseTemplate::StaticClass()) &&
			(RawSubtype==static_cast<int32>(EMT2UseSubType::AbilityUp) || RawSubtype==static_cast<int32>(EMT2UseSubType::Affect)))
		{
			const int32 ApplyIndex=RawSubtype==static_cast<int32>(EMT2UseSubType::AbilityUp) ? 0 : 1;
			EMT2ItemBonusType Apply;
			if (Definition.Values.IsValidIndex(ApplyIndex) && !MT2ItemSemanticTypes::TryDecodeBonus(Definition.Values[ApplyIndex],Apply))
			{
				UE_LOG(LogTemp,Error,TEXT("Item %d has unsupported APPLY ID %d; template not modified."),Definition.Vnum,Definition.Values[ApplyIndex]);
				return nullptr;
			}
		}
		const UEnum* ClosedSubtype=nullptr;
		if (ParentClass->IsChildOf(UMT2ItemWeaponTemplate::StaticClass())) { ClosedSubtype=StaticEnum<EMT2WeaponSubType>(); }
		else if (ParentClass->IsChildOf(UMT2ItemArmorTemplate::StaticClass())) { ClosedSubtype=StaticEnum<EMT2ArmorSubType>(); }
		else if (ParentClass->IsChildOf(UMT2ItemUseTemplate::StaticClass())) { ClosedSubtype=StaticEnum<EMT2UseSubType>(); }
		else if (ParentClass->IsChildOf(UMT2ItemAutoUseTemplate::StaticClass())) { ClosedSubtype=StaticEnum<EMT2AutoUseSubType>(); }
		else if (ParentClass->IsChildOf(UMT2ItemMetinStoneTemplate::StaticClass())) { ClosedSubtype=StaticEnum<EMT2MetinSubType>(); }
		else if (ParentClass->IsChildOf(UMT2ItemCostumeTemplate::StaticClass())) { ClosedSubtype=StaticEnum<EMT2CostumeSubType>(); }
		if (ClosedSubtype && (RawSubtype<0 || RawSubtype>=254 || !ClosedSubtype->IsValidEnumValue(RawSubtype)))
		{
			UE_LOG(LogTemp, Error, TEXT("Item %d has unsupported subtype %d for %s; raw import data is retained, template not modified."),Definition.Vnum,RawSubtype,*ParentClass->GetName());
			return nullptr;
		}
		bOutCreated = (Blueprint == nullptr);
		if (!Blueprint)
		{
			UPackage* Package = CreatePackage(*PackageName);
			Blueprint = FKismetEditorUtilities::CreateBlueprint(
				ParentClass, Package, *Name, BPTYPE_Normal,
				UBlueprint::StaticClass(), UBlueprintGeneratedClass::StaticClass(), TEXT("MT2ItemImporter"));
			if (!Blueprint)
			{
				return nullptr;
			}
			// GeneratedClass/its CDO don't exist until the Blueprint has compiled at least once.
			FKismetEditorUtilities::CompileBlueprint(Blueprint);
			FAssetRegistryModule::AssetCreated(Blueprint);
		}
		else if (Blueprint->ParentClass != ParentClass)
		{
			Blueprint->ParentClass = ParentClass;
			FBlueprintEditorUtils::RefreshAllNodes(Blueprint);
			FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
			FKismetEditorUtilities::CompileBlueprint(Blueprint);
		}

		if (UMT2ItemTemplate* Defaults = Cast<UMT2ItemTemplate>(Blueprint->GeneratedClass->GetDefaultObject()))
		{
			Defaults->Modify();
			Defaults->Vnum = Definition.Vnum;
			Defaults->InternalName = Definition.InternalName;
			Defaults->DisplayName = FText::FromString(Definition.DisplayName);
			Defaults->Description = FText::FromString(Definition.Description);
			Defaults->Icon = Definition.IconObjectPath.IsEmpty()
				? nullptr : TSoftObjectPtr<UTexture2D>(FSoftObjectPath(Definition.IconObjectPath));
			Defaults->WorldMesh = Definition.WorldMeshObjectPath.IsEmpty()
				? nullptr : TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(Definition.WorldMeshObjectPath));
			Defaults->InventorySize = FMath::Max(Definition.Size, 1);
			Defaults->MaxStackSize = (Definition.Flags & UMT2ItemTemplate::StackableFlag) != 0
				? UMT2GameplaySettings::Get().MaximumItemStackSize : 1;
			Defaults->VnumRange = Definition.VnumRange;
			Defaults->Weight = Definition.Weight;
			Defaults->BuyPrice = Definition.BuyPrice;
			Defaults->SellPrice = Definition.SellPrice;
			Defaults->AntiFlags = Definition.AntiFlags;
			Defaults->Flags = Definition.Flags;
			Defaults->ImmuneFlags = Definition.ImmuneFlags;
			Defaults->RefinedVnum = Definition.RefinedVnum;
			Defaults->ResetImportedItemReferences();
			Defaults->RefineSet = Definition.RefineSet;
			Defaults->PreviousRefinedVnum = Definition.PreviousRefinedVnum;
			Defaults->RefinementLevel = Definition.RefinementLevel;
			Defaults->RefinementRecipe = Definition.RefinementRecipe;
			Defaults->AlterToMagicItemPercent = Definition.AlterToMagicItemPercent;
			Defaults->Applies = Definition.Applies;
			Defaults->Limits = Definition.Limits;
			Defaults->DefaultInstanceData = Definition.DefaultInstanceData;
			Defaults->bTypedFamilyDefaults = false;
			if (auto* Blend = Cast<UMT2ItemBlendTemplate>(Defaults)) Blend->Blend = Record.Blend;
			if (auto* Fish = Cast<UMT2ItemFishTemplate>(Defaults))
			{
				Fish->FishSubType = Definition.SubType.Fish;
				Fish->Fish = Record.Fish;
			}
			UMT2MountItemTemplate* MountItem = Cast<UMT2MountItemTemplate>(Defaults);
			UMT2ItemUniqueSpecialRideTemplate* RideSeal = Cast<UMT2ItemUniqueSpecialRideTemplate>(Defaults);
			if (Record.MountVnum > 0 && (MountItem || RideSeal))
			{
				const FString MountName = FString::Printf(TEXT("DA_Mount_%05d"), Record.MountVnum);
				const FString MountPath = NormalizeItemDestinationRoot(DestinationRoot) /
					TEXT("Logic/Mounts") / MountName + TEXT(".") + MountName;
				const TSoftObjectPtr<UMT2MountDefinition> Mount{FSoftObjectPath(MountPath)};
				if (RideSeal)
				{
					RideSeal->MountDefinition = Mount;
					RideSeal->MountBonus = Record.MountBonus;
				}
				else
				{
					MountItem->MountDefinition = Mount;
					MountItem->RideDurationSeconds = Record.MountDurationSeconds;
					MountItem->MinimumPlayerLevel = Record.MountMinimumPlayerLevel;
					MountItem->bConsumeOnMount = Record.bConsumeMountItem;
					MountItem->MountBonus = Record.MountBonus;
				}
			}
			if (UMT2HorseBookItemTemplate* HorseBook = Cast<UMT2HorseBookItemTemplate>(Defaults))
			{
				HorseBook->ManaCost = (Definition.Vnum - 50050) * 100;
				HorseBook->SummonSkillVnum = 131;
			}
			if (UMT2HorseCareItemTemplate* HorseCare = Cast<UMT2HorseCareItemTemplate>(Defaults))
			{
				HorseCare->Action = Definition.Vnum >= 50057
					? EMT2HorseCareAction::Revive : EMT2HorseCareAction::Feed;
			}

			if (UMT2ItemEquipmentTemplate* Equipment = Cast<UMT2ItemEquipmentTemplate>(Defaults))
			{
				Equipment->WearFlags = Definition.WearFlags;
				Equipment->DefaultSilverSocketCount =
					FMath::Clamp(Definition.GainSocketPercent, 0, 3);
				Equipment->DefaultGoldSocketCount = 0;
				Equipment->BonusAddonType = Definition.BonusAddonType;
				Equipment->Specular = Definition.Specular;
				for (int32 SocketIndex = 0;
					SocketIndex < Equipment->DefaultSilverSocketCount; ++SocketIndex)
				{
					FMT2MetinSocket& Socket =
						Defaults->DefaultInstanceData.EditMetinSockets().AddDefaulted_GetRef();
					Socket.Type = EMT2MetinSocketType::Silver;
				}
				for (int32 SocketIndex = 0;
					SocketIndex < FMath::Min(Equipment->DefaultGoldSocketCount,
						3 - Equipment->DefaultSilverSocketCount); ++SocketIndex)
				{
					FMT2MetinSocket& Socket =
						Defaults->DefaultInstanceData.EditMetinSockets().AddDefaulted_GetRef();
					Socket.Type = EMT2MetinSocketType::Gold;
				}
			}
			if (UMT2ItemWeaponTemplate* Weapon = Cast<UMT2ItemWeaponTemplate>(Defaults))
			{
				Weapon->WeaponSubType = static_cast<EMT2WeaponSubType>(Definition.SubType.ToLegacy());
				Weapon->MagicDamageMin = Definition.Values.IsValidIndex(1) ? Definition.Values[1] : 0;
				Weapon->MagicDamageMax = Definition.Values.IsValidIndex(2) ? Definition.Values[2] : 0;
				Weapon->PhysicalDamageMin = Definition.Values.IsValidIndex(3) ? Definition.Values[3] : 0;
				Weapon->PhysicalDamageMax = Definition.Values.IsValidIndex(4) ? Definition.Values[4] : 0;
				Weapon->RefinementDamage = Definition.Values.IsValidIndex(5) ? Definition.Values[5] : 0;
			}
			if (auto* Extractor = Cast<UMT2ItemExtractTemplate>(Defaults))
			{
				Extractor->BonusPercent = Definition.Values.IsValidIndex(0) ? FMath::Max(Definition.Values[0], 0) : 0;
			}
			// USE / AUTOUSE items key their behaviour off the sub-type (USE_POTION, USE_ABILITY_UP, ...);
			// without this every use-item defaults to sub-type 0 and e.g. speed potions never trigger.
			if (UMT2ItemUseTemplate* Use = Cast<UMT2ItemUseTemplate>(Defaults))
			{
				Use->UseSubType = static_cast<EMT2UseSubType>(Definition.SubType.ToLegacy());
				if (UMT2ItemMetinRemovalTemplate* Removal =
					Cast<UMT2ItemMetinRemovalTemplate>(Defaults))
				{
					Removal->RemovalMode = bIsConfiguredSingleRemovalItem ||
						Use->UseSubType != EMT2UseSubType::Detachment
						? EMT2MetinRemovalMode::SingleStone
						: EMT2MetinRemovalMode::AllStones;
				}
				if (auto* Talisman = Cast<UMT2ItemUseTalismanTemplate>(Defaults))
				{
					// VALUE0 3 and 4 have no behavior in the original server.
					const int32 LegacyKind = Definition.Values.IsValidIndex(0) ? Definition.Values[0] : 0;
					Talisman->Kind = LegacyKind == 1 ? EMT2TeleportScrollKind::Town
						: LegacyKind == 2 ? EMT2TeleportScrollKind::Location : EMT2TeleportScrollKind::None;
				}
				if (auto* FixedCharge = Cast<UMT2ItemUseTimeChargeFixedTemplate>(Defaults))
				{
					FixedCharge->ChargeSeconds = Definition.Values.IsValidIndex(0) ? FMath::Max(Definition.Values[0], 0) : 0;
				}
				if (auto* PercentCharge = Cast<UMT2ItemUseTimeChargePercentTemplate>(Defaults))
				{
					PercentCharge->ChargePercent = Definition.Values.IsValidIndex(0) ? FMath::Clamp(Definition.Values[0], 0, 100) : 0;
				}
				if (auto* Scroll = Cast<UMT2ItemRefinementScrollTemplate>(Defaults);
					Scroll && !PopulateRefinementScroll(Definition, *Scroll))
				{
					UE_LOG(LogTemp, Error, TEXT("Item %d has an unsupported refinement scroll kind."), Definition.Vnum);
				}
				Use->AffectType = FMT2AffectIdentifier();
				Use->BuffDurationSeconds = 0;
				if (UMT2ItemUseRecipeTemplate* Recipe = Cast<UMT2ItemUseRecipeTemplate>(Use))
				{
					Recipe->Recipe = FMT2ItemRecipeDefinition();
				}
				if (UMT2ItemUseCreateStoneTemplate* CreateStone = Cast<UMT2ItemUseCreateStoneTemplate>(Use))
				{
					CreateStone->StoneResults.Reset();
				}
				if (auto* Recovery = Cast<UMT2ItemRecoveryTemplate>(Use))
				{
					Recovery->HealthRecovery = Definition.Values.IsValidIndex(0) ? Definition.Values[0] : 0;
					Recovery->ManaRecovery = Definition.Values.IsValidIndex(1) ? Definition.Values[1] : 0;
				}
				if (auto* InstantPotion = Cast<UMT2ItemUsePotionNoDelayTemplate>(Use))
				{
					InstantPotion->HealthRecoveryPercent = Definition.Values.IsValidIndex(3) ? Definition.Values[3] : 0;
					InstantPotion->ManaRecoveryPercent = Definition.Values.IsValidIndex(4) ? Definition.Values[4] : 0;
				}
				if (UMT2ItemUseBaitTemplate* Bait = Cast<UMT2ItemUseBaitTemplate>(Use))
				{
					Bait->BaitPower = Definition.Values.IsValidIndex(0) ? Definition.Values[0] : 0;
				}
				if (auto* ContinuedPotion = Cast<UMT2ItemUsePotionContinueTemplate>(Use))
				{
					ContinuedPotion->RecoveryDurationSeconds = Definition.Values.IsValidIndex(2) ? Definition.Values[2] : 0;
					// Old child CDO delta archives still inherit this hidden compatibility default.
					Use->BuffDurationSeconds = ContinuedPotion->RecoveryDurationSeconds;
				}
				else if (auto* Ability = Cast<UMT2ItemUseAbilityUpTemplate>(Use))
				{
					Use->GrantedBonus = static_cast<EMT2ItemBonusType>(
						Definition.Values.IsValidIndex(0) ? Definition.Values[0] : 0);
					Use->BuffDurationSeconds =
						Definition.Values.IsValidIndex(1) ? Definition.Values[1] : 0;
					Use->GrantedBonusValue =
						Definition.Values.IsValidIndex(2) ? Definition.Values[2] : 0;
					Ability->BonusType = Use->GrantedBonus;
					Ability->BonusAmount = Use->GrantedBonusValue;
					Ability->DurationSeconds = Use->BuffDurationSeconds;
				}
				else if (auto* Affect = Cast<UMT2ItemUseAffectTemplate>(Use))
				{
					// USE_AFFECT: Value0=affect id, Value1=EApplyTypes, Value2=magnitude,
					// Value3=duration. This covers the premium rings/gloves/medals generically.
					Use->AffectType = FMT2AffectIdentifier::FromLegacyId(Definition.Values.IsValidIndex(0) ? Definition.Values[0] : 0);
					Use->GrantedBonus = static_cast<EMT2ItemBonusType>(
						Definition.Values.IsValidIndex(1) ? Definition.Values[1] : 0);
					Use->GrantedBonusValue =
						Definition.Values.IsValidIndex(2) ? Definition.Values[2] : 0;
					Use->BuffDurationSeconds =
						Definition.Values.IsValidIndex(3) ? Definition.Values[3] : 0;
					if (Definition.Vnum > 50800 && Definition.Vnum <= 50820)
						Use->AffectType = FMT2AffectIdentifier::FromBuiltin(EMT2BuiltinAffect::ExperienceBonusEuropeFree);
					Affect->EffectIdentity = Use->AffectType;
					Affect->BonusType = Use->GrantedBonus;
					Affect->BonusAmount = Use->GrantedBonusValue;
					Affect->DurationSeconds = Use->BuffDurationSeconds;
				}
			}
			if (UMT2ItemAutoRecoveryTemplate* AutoRecovery =
				Cast<UMT2ItemAutoRecoveryTemplate>(Defaults))
			{
				AutoRecovery->RecoveryCapacity =
					Definition.Values.IsValidIndex(0) ? FMath::Max(Definition.Values[0], 0) : 0;
				AutoRecovery->Resource = AutoRecoveryResource.GetValue();
				Defaults->DefaultInstanceData.EditAutoRecoveryState().MaximumAmount = AutoRecovery->RecoveryCapacity;
				Defaults->DefaultInstanceData.EditAutoRecoveryState().RemainingAmount = AutoRecovery->RecoveryCapacity;
				Defaults->DefaultInstanceData.EditAutoRecoveryState().bActive = false;
			}
			else if (UMT2ItemAutoUseTemplate* AutoUse = Cast<UMT2ItemAutoUseTemplate>(Defaults))
			{
				AutoUse->AutoUseSubType = static_cast<EMT2AutoUseSubType>(Definition.SubType.ToLegacy());
			}
			if (auto* KarmaIncrease = Cast<UMT2KarmaIncreaseItemTemplate>(Defaults))
			{
				KarmaIncrease->KarmaGranted = Definition.Values.IsValidIndex(0) ? FMath::Max(Definition.Values[0], 0) : 0;
				KarmaIncrease->CooldownHours = Definition.Values.IsValidIndex(1) ? FMath::Max(Definition.Values[1], 0) : 0;
			}
			if (auto* HorseTraining = Cast<UMT2HorseTrainingBookItemTemplate>(Defaults))
			{
				HorseTraining->SuccessChancePercent = Definition.Values.IsValidIndex(1) ? FMath::Clamp(Definition.Values[1], 0, 100) : 0;
			}
			if (auto* Training = Cast<UMT2SkillTrainingBookItemTemplate>(Defaults))
			{
				PopulateTrainingBook(DestinationRoot, Definition, *Training);
			}
			if (auto* Gift = Cast<UMT2RewardGroupItemTemplate>(Defaults))
			{
				// Legacy char_item.cpp: rose 50024 and candy 50032 refuse men, chocolate 50025 and rose 50031 refuse women.
				const bool bForWomen = Definition.Vnum == 50024 || Definition.Vnum == 50032;
				Gift->bRestrictSex = bForWomen || Definition.Vnum == 50025 || Definition.Vnum == 50031;
				Gift->RequiredSex = bForWomen ? EMT2CharacterSex::Female : EMT2CharacterSex::Male;
			}
			if (auto* Bundle = Cast<UMT2PrivateShopItemTemplate>(Defaults))
			{
				Bundle->bRemembersPrices = Definition.Vnum == 71049;
				Bundle->UseSubType = EMT2UseSubType::Special;
			}
			if (auto* Dye = Cast<UMT2HairDyeItemTemplate>(Defaults))
			{
				Dye->HairShape = Definition.Vnum - 70201;
			}
			if (auto* Festival = Cast<UMT2FestivalBonusItemTemplate>(Defaults))
			{
				auto Value = [&Definition](int32 Index)
				{
					return Definition.Values.IsValidIndex(Index) ? FMath::Max(Definition.Values[Index], 0) : 0;
				};
				const bool bNogPouch = Definition.Vnum == 50216;
				Festival->EffectIdentity = FMT2AffectIdentifier::FromBuiltin(
					bNogPouch ? EMT2BuiltinAffect::NoGoodAbility : EMT2BuiltinAffect::RamadanAbility);
				Festival->DurationSeconds = Value(0);
				Festival->MovementSpeed = Value(1);
				Festival->AttackPercent = Value(2);
				Festival->ExperiencePercent = Value(3);
				Festival->bRejectWhileActive = bNogPouch;
			}
			// These items carry no usable values in item_proto; everything comes from legacy char_item.cpp.
			const auto EtcEffect = [](const TCHAR* Folder, const FString& Name)
			{
				return TSoftObjectPtr<UParticleSystem>(FSoftObjectPath(
					UMT2PathSettings::Format(TEXT("EtcEffectTemplate"), TEXT("%s%s%s"), Folder, Name, Name)));
			};
			const auto FireworkSound = [](const FString& Name)
			{
				return TSoftObjectPtr<USoundBase>(FSoftObjectPath(
					UMT2PathSettings::Format(TEXT("EtcSoundTemplate"), TEXT("%s%s%s"), TEXT("firecracker"), Name, Name)));
			};
			if (auto* Firework = Cast<UMT2FireworkItemTemplate>(Defaults))
			{
				Firework->FlightEffect = EtcEffect(TEXT("firecracker"), TEXT("PS_firecracker_fly"));
				Firework->FlightSound = FireworkSound(TEXT("flying"));
				Firework->Bursts.Reset();
				const bool bRandom = Definition.Vnum == 71013;
				const int32 First = bRandom ? 1 : Definition.Vnum - 50099;
				for (int32 Index = First; Index <= (bRandom ? 6 : First); ++Index)
				{
					FMT2FireworkBurst& Burst = Firework->Bursts.AddDefaulted_GetRef();
					const bool bChristmas = Index == 7;
					Burst.Effect = EtcEffect(TEXT("firecracker"), bChristmas
						? FString(TEXT("PS_firecracker_xmas")) : FString::Printf(TEXT("PS_firecracker_%d"), Index));
					Burst.Sound = FireworkSound(bChristmas ? TEXT("firecracker_xmas") : TEXT("firework"));
					Burst.SpinDegreesPerSecond = Index >= 4 && Index <= 6 ? 3000.0f : 300.0f;
				}
			}
			// Invisibility items keep the values of their own class.
			if (auto* Timed = Cast<UMT2TimedEffectItemTemplate>(Defaults); Timed && !Timed->IsA<UMT2ItemUseInvisibilityTemplate>())
			{
				const bool bFishPill = Definition.Vnum == 27610;
				Timed->EffectIdentity = FMT2AffectIdentifier::FromBuiltin(
					bFishPill ? EMT2BuiltinAffect::FishMindPill : EMT2BuiltinAffect::ChinaFirework);
				Timed->EffectFlag = bFishPill ? EMT2EffectFlag::FishMind : EMT2EffectFlag::None;
				Timed->BonusType = bFishPill ? EMT2ItemBonusType::None : EMT2ItemBonusType::StunChance;
				Timed->BonusValue = bFishPill ? 0 : 30;
				Timed->DurationSeconds = bFishPill ? 20 * 60 : 5 * 60;
				if (!bFishPill)
				{
					Timed->UseEffect = EtcEffect(TEXT("firecracker"), Definition.Vnum == 50107
						? TEXT("PS_newyear_firecracker") : TEXT("PS_paing_i"));
					Timed->UseSound = FireworkSound(TEXT("china_firecracker"));
				}
			}
			if (auto* Detector = Cast<UMT2DetectorItemTemplate>(Defaults))
			{
				Detector->SignalEffects.Reset();
				Detector->SignalEffects.Add(EMT2DetectorSignal::Found, EtcEffect(TEXT("firecracker"), TEXT("PS_find_out")));
				Detector->SignalEffects.Add(EMT2DetectorSignal::Small, EtcEffect(TEXT("compass"), TEXT("PS_appear_small")));
				Detector->SignalEffects.Add(EMT2DetectorSignal::Medium, EtcEffect(TEXT("compass"), TEXT("PS_appear_middle")));
				Detector->SignalEffects.Add(EMT2DetectorSignal::Large, EtcEffect(TEXT("compass"), TEXT("PS_appear_large")));
				Detector->SignalSound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(UMT2PathSettings::Path(TEXT("DetectorSound"))));
			}
			if (auto* Refill = Cast<UMT2ResourceRefillItemTemplate>(Defaults))
			{
				Refill->Resource = Definition.Vnum == 50020 ? EMT2RefillResource::Health
					: Definition.Vnum == 50021 ? EMT2RefillResource::Mana : EMT2RefillResource::Stamina;
			}
			if (UMT2KarmaRecoveryItemTemplate* KarmaRecovery = Cast<UMT2KarmaRecoveryItemTemplate>(Defaults))
			{
				// Legacy Value0 is raw alignment; the template is authored in displayed points.
				KarmaRecovery->KarmaRestored = Definition.Values.IsValidIndex(0) ? FMath::Max(Definition.Values[0], 0) / 10 : 0;
			}
			if (UMT2MobLureItemTemplate* MobLure = Cast<UMT2MobLureItemTemplate>(Defaults))
			{
				MobLure->LureRadius = 5000.0f;
				MobLure->AggroChancePercent = 50;
			}
			if (UMT2ItemArmorTemplate* Armor = Cast<UMT2ItemArmorTemplate>(Defaults))
			{
				Armor->ArmorSubType = static_cast<EMT2ArmorSubType>(Definition.SubType.ToLegacy());
				Armor->Defense = Definition.Values.IsValidIndex(1) ? Definition.Values[1] : 0;
				Armor->ArmorShapeId = Definition.Values.IsValidIndex(3) ? Definition.Values[3] : 0;
				Armor->RefinementDefense = Definition.Values.IsValidIndex(5) ? Definition.Values[5] : 0;
				Armor->ArmorMesh = nullptr;
				PopulateBodyVariants(
					DestinationRoot, Definition.ArmorVisuals, Armor->ArmorMeshVariants, OutPackagesToSave);
			}
			if (UMT2ItemUniqueTemplate* Unique = Cast<UMT2ItemUniqueTemplate>(Defaults))
			{
				Unique->UniqueSubType = FMT2ItemUniqueSubtypeSelection::FromLegacy(Definition.SubType.ToLegacy());
				PopulateUniqueItemEffects(Record, *Unique);
			}
			if (UMT2ItemMetinStoneTemplate* MetinStone =
				Cast<UMT2ItemMetinStoneTemplate>(Defaults))
			{
				MetinStone->MetinSubType = static_cast<EMT2MetinSubType>(Definition.SubType.ToLegacy());
				MetinStone->CompatibleWearFlags = Definition.WearFlags;
				MetinStone->RequiredSocketGrade = static_cast<EMT2RequiredMetinSocketGrade>(FMath::Clamp(
					Definition.Values.IsValidIndex(2) ? Definition.Values[2] : 1, 1, 2));
				MetinStone->StoneCategory =
					Definition.Values.IsValidIndex(5) ? Definition.Values[5] : 0;
			}
			if (UMT2ItemSkillBookTemplate* SkillBook =
				Cast<UMT2ItemSkillBookTemplate>(Defaults))
			{
				SkillBook->SkillVnum =
					Definition.Values.IsValidIndex(0) ? Definition.Values[0] : 0;
			}
			if (UMT2ItemRodTemplate* Rod = Cast<UMT2ItemRodTemplate>(Defaults))
			{
				Rod->FishingDelayTenths = Definition.Values.IsValidIndex(0) ? Definition.Values[0] : 0;
				Rod->PracticeChanceDenominator = Definition.Values.IsValidIndex(1) ? Definition.Values[1] : 0;
				Rod->RefinementFailureVnum = Definition.Values.IsValidIndex(4) ? Definition.Values[4] : 0;
				Rod->ImprovementPointsRequired =
					Definition.Values.IsValidIndex(2) ? Definition.Values[2] : 0;
				Rod->RefinementSuccessPercent =
					Definition.Values.IsValidIndex(3) ? Definition.Values[3] : 0;
			}
			if (UMT2ItemPickTemplate* Pick = Cast<UMT2ItemPickTemplate>(Defaults))
			{
				// Pick vnums start at 29101, not at a multiple of ten. Legacy grade comes from the name.
				FString BaseName, GradeText;
				Pick->RefinementLevel = Definition.InternalName.Split(TEXT("+"), &BaseName, &GradeText, ESearchCase::CaseSensitive, ESearchDir::FromEnd)
					? FMath::Clamp(FCString::Atoi(*GradeText), 0, 9) : 0;
				Pick->PracticeChanceDenominator = Definition.Values.IsValidIndex(1) ? Definition.Values[1] : 0;
				Pick->ImprovementPointsRequired =
					Definition.Values.IsValidIndex(2) ? Definition.Values[2] : 0;
				Pick->RefinementSuccessPercent =
					Definition.Values.IsValidIndex(3) ? Definition.Values[3] : 0;
			}
			if (UMT2ItemCostumeTemplate* Costume = Cast<UMT2ItemCostumeTemplate>(Defaults))
			{
				Costume->CostumeSubType = static_cast<EMT2CostumeSubType>(Definition.SubType.ToLegacy());
				Costume->HairShapeId =
					Definition.Values.IsValidIndex(3) ? Definition.Values[3] : 0;
				PopulateBodyVariants(
					DestinationRoot, Definition.ArmorVisuals, Costume->BodyMeshVariants, OutPackagesToSave);
				Costume->HairMeshVariants.Reset();
				for (const FMT2ItemHairVisualDefinition& DefinitionVisual : Definition.HairVisuals)
				{
					FMT2HairMeshVariant& Variant =
						Costume->HairMeshVariants.AddDefaulted_GetRef();
					Variant.Race = static_cast<EMT2CharacterRace>(DefinitionVisual.Race);
					Variant.Sex = static_cast<EMT2CharacterSex>(DefinitionVisual.Sex);
					Variant.Mesh = TSoftObjectPtr<USkeletalMesh>(
						FSoftObjectPath(DefinitionVisual.MeshObjectPath));
					Variant.DiffuseTexture = TSoftObjectPtr<UTexture2D>(
						FSoftObjectPath(DefinitionVisual.TextureObjectPath));
				}
			}
		}

		// Recompiling is what actually bakes the CDO changes into the class, instead of leaving them
		// silently stuck on whatever the CDO held at the last compile (same fix as the mob importer).
		if (auto* Defaults = Cast<UMT2ItemTemplate>(Blueprint->GeneratedClass->GetDefaultObject())) Defaults->FinalizeFamilyDefaults();
		FKismetEditorUtilities::CompileBlueprint(Blueprint);
		Blueprint->MarkPackageDirty();
		return Blueprint;
	}

	UMT2MountDefinition* CreateMountDefinition(
		const FString& DestinationRoot, int32 MountVnum,
		TArray<UPackage*>& OutPackagesToSave, FString& OutError)
	{
		const FString Name = FString::Printf(TEXT("DA_Mount_%05d"), MountVnum);
		const FString PackageName = NormalizeItemDestinationRoot(DestinationRoot) /
			TEXT("Logic/Mounts") / Name;
		const FString ObjectPath = PackageName + TEXT(".") + Name;
		UMT2MountDefinition* Definition = LoadObject<UMT2MountDefinition>(nullptr, *ObjectPath);
		if (!Definition)
		{
			UPackage* Package = CreatePackage(*PackageName);
			Definition = NewObject<UMT2MountDefinition>(
				Package, *Name, RF_Public | RF_Standalone | RF_Transactional);
			if (!Definition)
			{
				OutError = FString::Printf(TEXT("Mount %d: definition asset could not be created."), MountVnum);
				return nullptr;
			}
			FAssetRegistryModule::AssetCreated(Definition);
		}

		const UMT2VnumRegistry* Registry = LoadObject<UMT2VnumRegistry>(
			nullptr, UMT2PathSettings::Path(TEXT("VnumRegistry")));
		const TSoftClassPtr<AMT2Mob>* MobClassPtr = Registry
			? Registry->GetMobClasses().Find(MountVnum) : nullptr;
		UClass* MobClass = MobClassPtr ? MobClassPtr->LoadSynchronous() : nullptr;
		const AMT2Mob* MobDefaults = MobClass ? Cast<AMT2Mob>(MobClass->GetDefaultObject()) : nullptr;
		if (!MobDefaults || !MobDefaults->GetMesh() || !MobDefaults->GetMesh()->GetSkeletalMeshAsset())
		{
			OutError = FString::Printf(
				TEXT("Mount %d: imported mob Blueprint is missing from the VNUM registry or has no mesh."),
				MountVnum);
			return nullptr;
		}

		Definition->Modify();
		Definition->Vnum = MountVnum;
		Definition->DisplayName = FText::FromString(MobDefaults->GetMobDisplayName());
		Definition->Mesh = MobDefaults->GetMesh()->GetSkeletalMeshAsset();
		Definition->AnimationClass = MobDefaults->GetMesh()->GetAnimClass();
		// Imported mob meshes already carry the Granny-to-UE axis correction on their component.
		// Preserve it when the same mesh is rendered as a mount child.
		Definition->MountRelativeTransform = MobDefaults->GetMesh()->GetRelativeTransform();
		Definition->MountRelativeTransform.SetLocation(FVector::ZeroVector);
		Definition->RiderRelativeTransform = FTransform::Identity;
		// mob_proto movement speed uses 100 as the normal player baseline. Mount rows are normally
		// 150, so preserve the source-defined 1.5x riding speed instead of leaving every mount at 1x.
		if (const UMT2CombatStatsComponent* CombatStats = MobDefaults->GetCombatStatsComponent())
		{
			Definition->MovementSpeedMultiplier =
				FMath::Max(static_cast<float>(CombatStats->GetBaseStats().MovementSpeed) / 100.0f, 0.01f);
		}
		Definition->MountKind = MountVnum >= 20101 && MountVnum <= 20109
			? EMT2MountKind::Horse : EMT2MountKind::SpecialMount;
		// The mounts that grow come in three grades: beginner, battle and military. Groups of four races,
		// then single reindeer and dinosaurs. Only military ones allow horse skills (char_skill.cpp),
		// beginners cannot attack (pvp.cpp) and each grade is faster (questlua_pc.cpp, pc_mount).
		int32 Grade = MountVnum >= 20201 && MountVnum <= 20212 ? (MountVnum - 20201) / 4 + 1
			: (MountVnum >= 20213 && MountVnum <= 20218) ? (MountVnum - 20213) % 3 + 1
			: (MountVnum >= 20223 && MountVnum <= 20225) ? MountVnum - 20222 : 0;
		const bool bHorse = Definition->MountKind == EMT2MountKind::Horse;
		Definition->bCanAttack = Grade != 1;
		Definition->bCanUseHorseSkills = bHorse || Grade == 3;
		// The original leaves the dinosaurs out of the speed table.
		Definition->MovementSpeedBonus = Grade > 0 && MountVnum <= 20218 ? 20 + Grade * 10 : 0;
		// The white lion and the royal tigers (char_battle.cpp, GiveExp).
		Definition->ExperiencePercent = MountVnum == 20114 || (MountVnum >= 20120 && MountVnum <= 20125) ? 30 : 0;
		Definition->MarkPackageDirty();
		OutPackagesToSave.AddUnique(Definition->GetOutermost());
		return Definition;
	}

	UBlueprint* CreateLootTableBlueprint(
		const FString& DestinationRoot, int32 Vnum, TArray<UPackage*>& OutPackagesToSave)
	{
		const FString Name = FString::Printf(TEXT("LT_Item_%05d"), Vnum);
		const FString PackageName =
			NormalizeItemDestinationRoot(DestinationRoot) / UMT2PathSettings::Path(TEXT("Relative_Items_LootTables")) / Name;
		const FString ObjectPath = PackageName + TEXT(".") + Name;
		UBlueprint* Blueprint = LoadObject<UBlueprint>(nullptr, *ObjectPath);
		if (!Blueprint)
		{
			UPackage* Package = CreatePackage(*PackageName);
			Blueprint = FKismetEditorUtilities::CreateBlueprint(
				UMT2LootTable::StaticClass(), Package, *Name, BPTYPE_Normal,
				UBlueprint::StaticClass(), UBlueprintGeneratedClass::StaticClass(),
				TEXT("MT2ItemImporter"));
			if (!Blueprint)
			{
				return nullptr;
			}
			FKismetEditorUtilities::CompileBlueprint(Blueprint);
			FAssetRegistryModule::AssetCreated(Blueprint);
		}
		OutPackagesToSave.AddUnique(Blueprint->GetOutermost());
		return Blueprint;
	}
}

bool FMT2ItemImporter::ImportHairCatalog(const FString& SourceRoot, const FString& DestinationRoot, FString& OutError)
{
	TArray<FString> Warnings;
	const auto Shapes = LoadHairShapeVisuals(SourceRoot, DestinationRoot, Warnings);
	for (const FString& Warning : Warnings) UE_LOG(LogTemp, Warning, TEXT("%s"), *Warning);
	if (!Warnings.IsEmpty() || Shapes.IsEmpty()) { OutError = TEXT("HairData tables could not be loaded."); return false; }
	const FString PackageName = NormalizeItemDestinationRoot(DestinationRoot) / TEXT("Logic/Items/DA_HairCatalog");
	UMT2HairCatalog* Catalog = LoadObject<UMT2HairCatalog>(nullptr, *(PackageName + TEXT(".DA_HairCatalog")));
	if (!Catalog)
	{
		Catalog = NewObject<UMT2HairCatalog>(CreatePackage(*PackageName), TEXT("DA_HairCatalog"), RF_Public | RF_Standalone);
		FAssetRegistryModule::AssetCreated(Catalog);
	}
	Catalog->Shapes.Reset();
	TArray<int32> Keys;
	Shapes.GetKeys(Keys); Keys.Sort();
	int32 Variants = 0;
	for (int32 Key : Keys)
	{
		FMT2HairShape& Entry = Catalog->Shapes.AddDefaulted_GetRef(); Entry.Shape = Key;
		for (const FMT2ItemHairVisualDefinition& Visual : Shapes[Key])
		{
			if (!FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(Visual.TextureObjectPath)))
			{ OutError = FString::Printf(TEXT("Missing hair texture: %s"), *Visual.TextureObjectPath); return false; }
			FMT2HairMeshVariant& Variant = Entry.Variants.AddDefaulted_GetRef();
			Variant.Race = static_cast<EMT2CharacterRace>(Visual.Race);
			Variant.Sex = static_cast<EMT2CharacterSex>(Visual.Sex);
			Variant.Mesh = TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(Visual.MeshObjectPath));
			Variant.DiffuseTexture = TSoftObjectPtr<UTexture2D>(FSoftObjectPath(Visual.TextureObjectPath));
			++Variants;
		}
	}
	Catalog->MarkPackageDirty();
	FSavePackageArgs Args; Args.TopLevelFlags = RF_Public | RF_Standalone;
	if (!UPackage::SavePackage(Catalog->GetPackage(), Catalog,
		*FPackageName::LongPackageNameToFilename(PackageName, FPackageName::GetAssetPackageExtension()), Args))
	{ OutError = TEXT("Could not save the hair catalog."); return false; }
	UE_LOG(LogTemp, Display, TEXT("Hair catalog: %d shapes, %d race/sex variants with existing meshes and textures."), Keys.Num(), Variants);
	return true;
}

bool FMT2ItemImporter::ImportOutfitBodies(
	const TArray<FMT2ItemImportRecord>& Records, const FString& DestinationRoot, FString& OutError)
{
	TArray<UPackage*> PackagesToSave;
	int32 Outfits = 0, Variants = 0;
	for (const FMT2ItemImportRecord& Record : Records)
	{
		const FMT2ItemDefinition& Definition = Record.Definition;
		if (Definition.ItemType != EMT2ItemType::Costume || Definition.SubType.ToLegacy() != 0) continue;
		UBlueprint* Blueprint = LoadObject<UBlueprint>(nullptr, *BuildBlueprintObjectPath(DestinationRoot, Definition));
		auto* Costume = Blueprint && Blueprint->GeneratedClass
			? Cast<UMT2ItemCostumeTemplate>(Blueprint->GeneratedClass->GetDefaultObject()) : nullptr;
		if (!Costume || Definition.ArmorVisuals.IsEmpty())
		{
			OutError += FString::Printf(TEXT("%d: %s\n"), Definition.Vnum,
				Costume ? TEXT("no imported body model.") : TEXT("no costume Blueprint."));
			continue;
		}
		Costume->Modify();
		PopulateBodyVariants(DestinationRoot, Definition.ArmorVisuals, Costume->BodyMeshVariants, PackagesToSave);
		FKismetEditorUtilities::CompileBlueprint(Blueprint);
		Blueprint->MarkPackageDirty();
		PackagesToSave.AddUnique(Blueprint->GetOutermost());
		++Outfits; Variants += Definition.ArmorVisuals.Num();
	}
	UE_LOG(LogTemp, Display, TEXT("Outfit bodies: %d outfits, %d race/sex variants."), Outfits, Variants);
	if (Outfits == 0) OutError += TEXT("No outfits found.");
	if (!PackagesToSave.IsEmpty() && !UEditorLoadingAndSavingUtils::SavePackages(PackagesToSave, true))
		OutError += TEXT("Could not save every outfit.");
	return OutError.IsEmpty();
}

bool FMT2ItemImporter::Discover(
	const FString& SourceRoot,
	const FString& DestinationRoot,
	TArray<FMT2ItemImportRecord>& OutRecords,
	TArray<FString>& OutWarnings,
	FString& OutError)
{
	OutRecords.Reset();
	OutWarnings.Reset();
	OutError.Reset();

	const FString ProtoPath = SourceRoot / UMT2PathSettings::Path(TEXT("Part_locale_en_item_proto"));
	if (!FPaths::FileExists(ProtoPath))
	{
		OutError = FString::Printf(TEXT("Could not find item_proto under %s"), *SourceRoot);
		return false;
	}

	FMT2ItemProtoReadResult ReadResult;
	FString ReadError;
	if (!FMT2ItemProtoReader::Read(ProtoPath, ReadResult, ReadError))
	{
		OutError = ReadError;
		return false;
	}
	OutWarnings.Append(ReadResult.Warnings);
	const TMap<int32, int32> AddonTypes = LoadServerAddonTypes(SourceRoot, OutWarnings);
	const TMap<int32, FMT2RefinementRecipe> RefinementRecipes =
		LoadRefinementRecipes(SourceRoot, OutWarnings);
	TMap<int32, int32> PreviousRefinedVnums;
	for (const FMT2ItemDefinition& Definition : ReadResult.Definitions)
	{
		if (Definition.RefinedVnum > 0)
		{
			PreviousRefinedVnums.Add(Definition.RefinedVnum, Definition.Vnum);
		}
	}

	TMap<int32, FItemListEntry> ItemList;
	const FString ListPath = SourceRoot / UMT2PathSettings::Path(TEXT("Part_locale_en_item_list"));
	if (!LoadItemList(ListPath, ItemList))
	{
		OutWarnings.Add(FString::Printf(
			TEXT("Could not read item_list.txt under %s; icons/meshes will be unresolved."), *SourceRoot));
	}

	// locale/en/itemdesc.txt: vnum \t English name \t description. The proto's LocaleName column
	// is terse/abbreviated; itemdesc carries the proper display strings, so it wins when present.
	struct FItemDescEntry
	{
		FString Name;
		FString Description;
	};
	TMap<int32, FItemDescEntry> ItemDescs;
	{
		FString DescContent;
		const FString DescPath = SourceRoot / UMT2PathSettings::Path(TEXT("Part_locale_en_itemdesc"));
		if (FFileHelper::LoadFileToString(DescContent, *DescPath))
		{
			TArray<FString> Lines;
			DescContent.ParseIntoArrayLines(Lines);
			for (const FString& Line : Lines)
			{
				TArray<FString> Columns;
				Line.ParseIntoArray(Columns, TEXT("\t"), /*bCullEmpty=*/false);
				if (Columns.Num() >= 2)
				{
					FItemDescEntry& Entry = ItemDescs.Add(FCString::Atoi(*Columns[0]));
					Entry.Name = Columns[1].TrimStartAndEnd();
					Entry.Description = Columns.IsValidIndex(2) ? Columns[2].TrimStartAndEnd() : FString();
				}
			}
		}
		else
		{
			OutWarnings.Add(FString::Printf(
				TEXT("Could not read %s; item names fall back to the proto locale column."), *DescPath));
		}
	}

	OutRecords.Reserve(ReadResult.Definitions.Num());
	const TMap<int32, TArray<FMT2ItemArmorVisualDefinition>> ArmorVisualsByShape =
		LoadArmorShapeVisuals(SourceRoot, DestinationRoot, OutWarnings);
	const TMap<int32, TArray<FMT2ItemHairVisualDefinition>> HairVisualsByShape =
		LoadHairShapeVisuals(SourceRoot, DestinationRoot, OutWarnings);
	int32 MappedBodyArmorCount = 0;
	int32 MappedCostumeHairCount = 0;
	for (FMT2ItemDefinition& Definition : ReadResult.Definitions)
	{
		Definition.BonusAddonType = FMT2ItemAddonSelection::FromLegacy(AddonTypes.FindRef(Definition.Vnum));
		Definition.RefinementLevel = Definition.Vnum % 10;
		Definition.PreviousRefinedVnum = Definition.RefinementLevel > 0
			? PreviousRefinedVnums.FindRef(Definition.Vnum) : 0;
		if (const FMT2RefinementRecipe* Recipe = RefinementRecipes.Find(Definition.RefineSet))
		{
			Definition.RefinementRecipe = *Recipe;
		}
		if (const FItemListEntry* Entry = ItemList.Find(Definition.Vnum))
		{
			Definition.IconObjectPath = Entry->IconObjectPath;
			Definition.WorldMeshObjectPath = Entry->WorldMeshObjectPath;
		}
		if (const FItemDescEntry* Desc = ItemDescs.Find(Definition.Vnum))
		{
			if (!Desc->Name.IsEmpty())
			{
				Definition.DisplayName = Desc->Name;
			}
			Definition.Description = Desc->Description;
		}
		// ARMOR_BODY uses Value3 as the legacy shape index passed to CInstanceBase::SetShape.
		if (Definition.ItemType == EMT2ItemType::Armor && Definition.SubType.ToLegacy() == 0 && Definition.Values.IsValidIndex(3))
		{
			if (const TArray<FMT2ItemArmorVisualDefinition>* Visuals = ArmorVisualsByShape.Find(Definition.Values[3]))
			{
				Definition.ArmorVisuals = *Visuals;
				MappedBodyArmorCount += Definition.ArmorVisuals.IsEmpty() ? 0 : 1;
			}
		}
		// COSTUME_BODY names its shape in the same tables and the same value.
		if (Definition.ItemType == EMT2ItemType::Costume && Definition.SubType.ToLegacy() == 0 && Definition.Values.IsValidIndex(3))
		{
			if (const TArray<FMT2ItemArmorVisualDefinition>* Visuals = ArmorVisualsByShape.Find(Definition.Values[3]))
			{
				Definition.ArmorVisuals = *Visuals;
			}
		}
		// COSTUME_HAIR uses Value3 as the HairIndex in each race's HairData table.
		if (Definition.ItemType == EMT2ItemType::Costume && Definition.SubType.ToLegacy() == 1 && Definition.Values.IsValidIndex(3))
		{
			if (const TArray<FMT2ItemHairVisualDefinition>* Visuals =
				HairVisualsByShape.Find(Definition.Values[3]))
			{
				Definition.HairVisuals = *Visuals;
				MappedCostumeHairCount += Definition.HairVisuals.IsEmpty() ? 0 : 1;
			}
		}
		FMT2ItemImportRecord& Record = OutRecords.AddDefaulted_GetRef();
		Record.Definition = MoveTemp(Definition);
	}

	TMap<FString, int32> ItemVnumsByName;
	for (const FMT2ItemImportRecord& Record : OutRecords)
	{
		if (!Record.Definition.InternalName.IsEmpty())
		{
			ItemVnumsByName.Add(Record.Definition.InternalName.ToLower(), Record.Definition.Vnum);
		}
		if (!Record.Definition.DisplayName.IsEmpty())
		{
			ItemVnumsByName.Add(Record.Definition.DisplayName.ToLower(), Record.Definition.Vnum);
		}
	}
	TMap<int32, FParsedLootCrateGroup> LootGroups =
		LoadSpecialItemGroups(SourceRoot, ItemVnumsByName, OutWarnings);
	const TMap<int32, FParsedMountItem> MountItems = LoadMountItems(SourceRoot, OutWarnings);
	TMap<int32, FMT2BlendDefinition> BlendDefinitions;
	{
		FString BlendText;
		const FString BlendPath = FString(UMT2PathSettings::Path(TEXT("LegacyServerLocaleRoot"))) / TEXT("blend.txt");
		FString BlendError;
		if (!FFileHelper::LoadFileToString(BlendText, *BlendPath) || !ParseBlendTable(BlendText, BlendDefinitions, BlendError))
		{
			OutError = FString::Printf(TEXT("Could not load blend table %s: %s"), *BlendPath, *BlendError);
			return false;
		}
	}
	ApplyUniqueItemRules(SourceRoot, OutRecords, OutWarnings);
	int32 ConfiguredLootCrates = 0;
	int32 ConfiguredMountItems = 0;
	TMap<int32, FMT2FishDefinition> FishDefinitions;
	{
		FString FishError;
		const FString FishPath = FString(UMT2PathSettings::Path(TEXT("LegacyServerLocaleRoot"))) / TEXT("fishing.txt");
		if (!LoadFishTable(FishPath, FishDefinitions, FishError))
		{
			OutError = FString::Printf(TEXT("Could not load fish table %s: %s"), *FishPath, *FishError);
			return false;
		}
	}
	for (FMT2ItemImportRecord& Record : OutRecords)
	{
		if (const auto* Blend = BlendDefinitions.Find(Record.Definition.Vnum)) Record.Blend = *Blend;
		if (const auto* Fish = FishDefinitions.Find(Record.Definition.Vnum)) Record.Fish = *Fish;
		// The classic horse licences are quest items, so item_proto does not identify their horse.
		// horse_rider.cpp maps grades 1/2/3 to races 20101/20104/20107.
		if (Record.Definition.Vnum >= 50051 && Record.Definition.Vnum <= 50053)
		{
			Record.MountVnum = 20101 + (Record.Definition.Vnum - 50051) * 3;
		}
		if (FParsedLootCrateGroup* Group = LootGroups.Find(Record.Definition.Vnum))
		{
			Record.LootCrateRewards = MoveTemp(Group->Rewards);
			Record.bLootCrateIndependentRolls = Group->bIndependentRolls;
			++ConfiguredLootCrates;
		}
		if (const FParsedMountItem* MountItem = MountItems.Find(Record.Definition.Vnum))
		{
			Record.MountVnum = MountItem->MountVnum;
			Record.MountDurationSeconds = MountItem->DurationSeconds;
			Record.MountMinimumPlayerLevel = MountItem->MinimumPlayerLevel;
			Record.bConsumeMountItem = MountItem->bConsumeItem;
			Record.MountBonus = MountItem->Bonus;
			++ConfiguredMountItems;
		}
	}

	OutWarnings.Add(FString::Printf(TEXT("Decoded %d item_proto rows."), OutRecords.Num()));
	OutWarnings.Add(FString::Printf(
		TEXT("Matched special_item_group rewards to %d imported loot crates."),
		ConfiguredLootCrates));
	OutWarnings.Add(FString::Printf(
		TEXT("Matched ride quest data to %d imported mount items."), ConfiguredMountItems));
	OutWarnings.Add(FString::Printf(
		TEXT("Resolved %d legacy armor shapes and %d body armor visual definitions."),
		ArmorVisualsByShape.Num(), MappedBodyArmorCount));
	OutWarnings.Add(FString::Printf(
		TEXT("Resolved %d legacy hair shapes and %d costume-hair visual definitions."),
		HairVisualsByShape.Num(), MappedCostumeHairCount));
	OutWarnings.Add(FString::Printf(
		TEXT("Loaded %d refinement recipes from db.sql."), RefinementRecipes.Num()));
	return !OutRecords.IsEmpty();
}

bool FMT2ItemImporter::Import(
	const TArray<FMT2ItemImportRecord>& Records,
	const FString& DestinationRoot,
	TFunctionRef<bool()> ShouldCancel,
	FMT2ItemImportResult& OutResult)
{
	OutResult = FMT2ItemImportResult();
	FScopedSlowTask Progress(
		static_cast<float>(Records.Num()), NSLOCTEXT("MT2ItemImporter", "Progress", "Creating Metin2 items..."));
	Progress.MakeDialog(true);
	TArray<UPackage*> PackagesToSave;
	TSet<int32> CreatedMountDefinitions;
	const UMT2VnumRegistry* VnumRegistry = LoadObject<UMT2VnumRegistry>(
		nullptr, UMT2PathSettings::Path(TEXT("VnumRegistry")));
	TArray<int32> RegisteredItemVnums;
	if (VnumRegistry)
	{
		VnumRegistry->GetItemTemplates().GenerateKeyArray(RegisteredItemVnums);
		RegisteredItemVnums.Sort();
	}
	auto ResolveRewardBlueprint = [&](int32 RewardVnum) -> UBlueprint*
	{
		const FString RewardName = FString::Printf(TEXT("BP_Item_%05d"), RewardVnum);
		const FString RewardObjectPath = NormalizeItemDestinationRoot(DestinationRoot) /
			UMT2PathSettings::Path(TEXT("Relative_Items_Blueprints")) / RewardName + TEXT(".") + RewardName;
		UBlueprint* ExactBlueprint = nullptr;
		if (FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(RewardObjectPath)))
		{
			ExactBlueprint = LoadObject<UBlueprint>(nullptr, *RewardObjectPath);
		}
		if (ExactBlueprint)
		{
			return ExactBlueprint;
		}
		if (!VnumRegistry)
		{
			return nullptr;
		}

		int32 Lower = 0;
		int32 Upper = RegisteredItemVnums.Num();
		while (Lower < Upper)
		{
			const int32 Middle = Lower + (Upper - Lower) / 2;
			if (RegisteredItemVnums[Middle] <= RewardVnum)
			{
				Lower = Middle + 1;
			}
			else
			{
				Upper = Middle;
			}
		}
		if (Lower <= 0)
		{
			return nullptr;
		}
		const TSoftClassPtr<UMT2ItemTemplate>* Candidate =
			VnumRegistry->GetItemTemplates().Find(RegisteredItemVnums[Lower - 1]);
		UClass* CandidateClass = Candidate ? Candidate->LoadSynchronous() : nullptr;
		const UMT2ItemTemplate* CandidateDefaults = CandidateClass
			? CandidateClass->GetDefaultObject<UMT2ItemTemplate>() : nullptr;
		if (!CandidateDefaults || CandidateDefaults->VnumRange <= 0 ||
			RewardVnum > CandidateDefaults->Vnum + CandidateDefaults->VnumRange)
		{
			return nullptr;
		}
		return Cast<UBlueprint>(CandidateClass->ClassGeneratedBy);
	};
	for (const FMT2ItemImportRecord& Record : Records)
	{
		if (Record.MountVnum <= 0 || CreatedMountDefinitions.Contains(Record.MountVnum))
		{
			continue;
		}
		CreatedMountDefinitions.Add(Record.MountVnum);
		FString MountError;
		if (!CreateMountDefinition(
			DestinationRoot, Record.MountVnum, PackagesToSave, MountError))
		{
			OutResult.Errors.Add(MoveTemp(MountError));
		}
	}

	for (const FMT2ItemImportRecord& Record : Records)
	{
		Progress.EnterProgressFrame(1.0f, FText::Format(
			NSLOCTEXT("MT2ItemImporter", "Item", "Creating item {0}: {1}"),
			FText::AsNumber(Record.Definition.Vnum), FText::FromString(Record.Definition.DisplayName)));
		if (Progress.ShouldCancel() || ShouldCancel())
		{
			break;
		}

		bool bCreated = false;
		UBlueprint* Blueprint = CreateItemBlueprint(
			DestinationRoot, Record, bCreated, PackagesToSave);
		if (!Blueprint)
		{
			OutResult.Errors.Add(FString::Printf(TEXT("%d: item Blueprint could not be created."), Record.Definition.Vnum));
			++OutResult.Skipped;
			continue;
		}
		bCreated ? ++OutResult.ItemBlueprintsCreated : ++OutResult.ItemBlueprintsUpdated;
		PackagesToSave.AddUnique(Blueprint->GetOutermost());
	}

	// Legacy ITEM_TREASURE_BOX and ITEM_TREASURE_KEY pair through Value0. Resolve this only after
	// every item Blueprint exists so imports remain independent of source row ordering.
	TMap<int32, const FMT2ItemImportRecord*> TreasureKeysByLockId;
	for (const FMT2ItemImportRecord& Record : Records)
	{
		if (Record.Definition.ItemType == EMT2ItemType::TreasureKey && Record.Definition.Values.IsValidIndex(0))
		{
			TreasureKeysByLockId.FindOrAdd(Record.Definition.Values[0], &Record);
		}
	}
	for (const FMT2ItemImportRecord& Record : Records)
	{
		if (Record.Definition.ItemType != EMT2ItemType::TreasureBox || !Record.Definition.Values.IsValidIndex(0))
		{
			continue;
		}
		UBlueprint* CrateBlueprint = LoadObject<UBlueprint>(
			nullptr, *BuildBlueprintObjectPath(DestinationRoot, Record.Definition));
		UMT2ItemLootCrateTemplate* CrateDefaults = CrateBlueprint
			? Cast<UMT2ItemLootCrateTemplate>(CrateBlueprint->GeneratedClass->GetDefaultObject())
			: nullptr;
		if (!CrateDefaults)
		{
			continue;
		}

		TSubclassOf<UMT2ItemTemplate> RequiredKey;
		if (const FMT2ItemImportRecord* const* KeyRecord =
			TreasureKeysByLockId.Find(Record.Definition.Values[0]))
		{
			if (UBlueprint* KeyBlueprint = LoadObject<UBlueprint>(
				nullptr, *BuildBlueprintObjectPath(DestinationRoot, (*KeyRecord)->Definition)))
			{
				RequiredKey = KeyBlueprint->GeneratedClass;
			}
		}
		CrateDefaults->Modify();
		CrateDefaults->RequiredKeyTemplate = RequiredKey;
		FKismetEditorUtilities::CompileBlueprint(CrateBlueprint);
		CrateBlueprint->MarkPackageDirty();
		PackagesToSave.AddUnique(CrateBlueprint->GetOutermost());
	}

	// Legacy USE_CREATE_STONE grants a uniform result from 28000..28013. Keep the authored template
	// free of numeric item references and resolve all result classes after every item Blueprint exists.
	for (const FMT2ItemImportRecord& Record : Records)
	{
		if (Record.Definition.ItemType != EMT2ItemType::Use ||
			Record.Definition.SubType.ToLegacy() != static_cast<int32>(EMT2UseSubType::CreateStone))
		{
			continue;
		}
		UBlueprint* SourceBlueprint = LoadObject<UBlueprint>(
			nullptr, *BuildBlueprintObjectPath(DestinationRoot, Record.Definition));
		UMT2ItemUseCreateStoneTemplate* CreateStoneDefaults = SourceBlueprint && SourceBlueprint->GeneratedClass
			? Cast<UMT2ItemUseCreateStoneTemplate>(SourceBlueprint->GeneratedClass->GetDefaultObject()) : nullptr;
		if (!CreateStoneDefaults)
		{
			OutResult.Errors.Add(FString::Printf(
				TEXT("%d: create-stone Blueprint is not based on UMT2ItemUseCreateStoneTemplate."),
				Record.Definition.Vnum));
			continue;
		}

		TArray<FMT2ItemCreateStoneResult> Results;
		bool bResolvedAll = true;
		for (int32 ResultVnum = 28000; ResultVnum <= 28013; ++ResultVnum)
		{
			UBlueprint* ResultBlueprint = ResolveRewardBlueprint(ResultVnum);
			if (!ResultBlueprint || !ResultBlueprint->GeneratedClass ||
				!ResultBlueprint->GeneratedClass->IsChildOf(UMT2ItemTemplate::StaticClass()))
			{
				OutResult.Errors.Add(FString::Printf(
					TEXT("%d: legacy create-stone result item %d has no imported Blueprint."),
					Record.Definition.Vnum, ResultVnum));
				bResolvedAll = false;
				continue;
			}
			const UMT2ItemTemplate* ResultDefaults =
				ResultBlueprint->GeneratedClass->GetDefaultObject<UMT2ItemTemplate>();
			const int32 VnumRangeOffset = ResultVnum - ResultDefaults->Vnum;
			if (VnumRangeOffset < 0 || VnumRangeOffset > ResultDefaults->VnumRange)
			{
				OutResult.Errors.Add(FString::Printf(
					TEXT("%d: create-stone result %d is not covered by its imported item-template range."),
					Record.Definition.Vnum, ResultVnum));
				bResolvedAll = false;
				continue;
			}
			FMT2ItemCreateStoneResult& Result = Results.AddDefaulted_GetRef();
			Result.ItemTemplate = TSubclassOf<UMT2ItemTemplate>(ResultBlueprint->GeneratedClass);
			Result.VnumRangeOffset = VnumRangeOffset;
		}
		if (!bResolvedAll || Results.Num() != 14)
		{
			OutResult.Errors.Add(FString::Printf(
				TEXT("%d: create-stone results are incomplete; the legacy uniform selection was not configured."),
				Record.Definition.Vnum));
			continue;
		}

		CreateStoneDefaults->Modify();
		CreateStoneDefaults->StoneResults = MoveTemp(Results);
		FKismetEditorUtilities::CompileBlueprint(SourceBlueprint);
		SourceBlueprint->MarkPackageDirty();
		PackagesToSave.AddUnique(SourceBlueprint->GetOutermost());
	}

	// Legacy clam and poison bottle outcomes are hardcoded in char_item.cpp. The clam uses the table for
	// servers with a configured locale (g_iUseLocale), which is the one this project's Italian data runs on.
	for (const FMT2ItemImportRecord& Record : Records)
	{
		if (ResolveLegacyDirectUseClass(Record.Definition) != UMT2RandomRewardItemTemplate::StaticClass()) continue;
		UBlueprint* Source = LoadObject<UBlueprint>(nullptr, *BuildBlueprintObjectPath(DestinationRoot, Record.Definition));
		auto* Defaults = Source && Source->GeneratedClass
			? Cast<UMT2RandomRewardItemTemplate>(Source->GeneratedClass->GetDefaultObject()) : nullptr;
		if (!Defaults) { continue; }
		const TArray<TPair<int32, int32>> Outcomes = Record.Definition.Vnum == 27987
			? TArray<TPair<int32, int32>>{{27990, 50}, {0, 45}, {27992, 2}, {27993, 2}, {27994, 1}}
			: TArray<TPair<int32, int32>>{{0, 1}};
		TArray<FMT2RandomItemReward> Rewards;
		bool bResolved = true;
		for (const auto& Outcome : Outcomes)
		{
			FMT2RandomItemReward& Reward = Rewards.AddDefaulted_GetRef();
			Reward.Weight = Outcome.Value;
			if (Outcome.Key == 0) continue;
			UBlueprint* Result = ResolveRewardBlueprint(Outcome.Key);
			const auto* ResultDefaults = Result && Result->GeneratedClass
				? Cast<UMT2ItemTemplate>(Result->GeneratedClass->GetDefaultObject()) : nullptr;
			if (!ResultDefaults || ResultDefaults->Vnum != Outcome.Key)
			{
				OutResult.Errors.Add(FString::Printf(TEXT("%d: reward item %d has no imported Blueprint."),
					Record.Definition.Vnum, Outcome.Key));
				bResolved = false;
				continue;
			}
			Reward.ItemTemplate = TSubclassOf<UMT2ItemTemplate>(Result->GeneratedClass);
		}
		if (!bResolved) continue;
		Defaults->Modify();
		Defaults->Rewards = MoveTemp(Rewards);
		FKismetEditorUtilities::CompileBlueprint(Source);
		Source->MarkPackageDirty();
		PackagesToSave.AddUnique(Source->GetOutermost());
	}

	// Legacy char_item.cpp info_4, info_7 and info_10: what the treasure detector finds, by number of uses.
	for (const FMT2ItemImportRecord& Record : Records)
	{
		if (ResolveLegacyDirectUseClass(Record.Definition) != UMT2TreasureDetectorItemTemplate::StaticClass()) continue;
		UBlueprint* Source = LoadObject<UBlueprint>(nullptr, *BuildBlueprintObjectPath(DestinationRoot, Record.Definition));
		auto* Defaults = Source && Source->GeneratedClass
			? Cast<UMT2TreasureDetectorItemTemplate>(Source->GeneratedClass->GetDefaultObject()) : nullptr;
		if (!Defaults) { continue; }
		struct FTreasureRow { int32 Tier, Vnum, Count, Chance; };
		static constexpr int32 TierUses[] = {4, 7, 10};
		static constexpr FTreasureRow Rows[] = {
			{0, 27999, 1, 25}, {0, 25100, 1, 15}, {0, 50001, 1, 10}, {0, 50003, 1, 50},
			{1, 27001, 10, 1}, {1, 27004, 10, 1}, {1, 27004, 10, 9}, {1, 27005, 10, 9}, {1, 27100, 1, 5}, {1, 27103, 1, 5},
			{1, 27101, 1, 10}, {1, 27104, 1, 10}, {1, 27999, 1, 14}, {1, 25040, 1, 5}, {1, 27410, 1, 5}, {1, 27600, 1, 5},
			{1, 25100, 1, 5}, {1, 50003, 1, 5},
			{2, 27001, 10, 8}, {2, 27004, 10, 6}, {2, 27002, 10, 12}, {2, 27005, 10, 12}, {2, 27100, 1, 9}, {2, 27103, 1, 9},
			{2, 27101, 1, 10}, {2, 27104, 1, 10}, {2, 27999, 1, 12}, {2, 25040, 1, 4}, {2, 50003, 1, 1}};
		bool bResolved = true;
		const auto ResolveItem = [&](int32 Vnum) -> TSubclassOf<UMT2ItemTemplate>
		{
			UBlueprint* Result = ResolveRewardBlueprint(Vnum);
			const auto* ResultDefaults = Result && Result->GeneratedClass
				? Cast<UMT2ItemTemplate>(Result->GeneratedClass->GetDefaultObject()) : nullptr;
			if (ResultDefaults && ResultDefaults->Vnum == Vnum) { return TSubclassOf<UMT2ItemTemplate>(Result->GeneratedClass); }
			OutResult.Errors.Add(FString::Printf(TEXT("%d: reward item %d has no imported Blueprint."), Record.Definition.Vnum, Vnum));
			bResolved = false;
			return nullptr;
		};
		TArray<FMT2DetectorRewardTier> Tiers;
		for (const int32 Uses : TierUses) { Tiers.AddDefaulted_GetRef().WithinUses = Uses; }
		for (const FTreasureRow& Row : Rows)
		{
			FMT2DetectorReward& Reward = Tiers[Row.Tier].Rewards.AddDefaulted_GetRef();
			Reward.ItemTemplate = ResolveItem(Row.Vnum);
			Reward.Count = Row.Count;
			Reward.ChancePercent = Row.Chance;
		}
		const TSubclassOf<UMT2ItemTemplate> Consolation = ResolveItem(27002);
		if (!bResolved) continue;
		Defaults->Modify();
		Defaults->RewardTiers = MoveTemp(Tiers);
		Defaults->ConsolationItem = Consolation;
		FKismetEditorUtilities::CompileBlueprint(Source);
		Source->MarkPackageDirty();
		PackagesToSave.AddUnique(Source->GetOutermost());
	}

	// Legacy USE_RECIPE stores item vnums in Value0..5. Resolve them to typed Blueprint classes
	// after all item Blueprints exist so source row ordering cannot break the references.
	for (const FMT2ItemImportRecord& Record : Records)
	{
		if (Record.Definition.ItemType != EMT2ItemType::Use ||
			Record.Definition.SubType.ToLegacy() != static_cast<int32>(EMT2UseSubType::Recipe))
		{
			continue;
		}
		UBlueprint* RecipeBlueprint = LoadObject<UBlueprint>(
			nullptr, *BuildBlueprintObjectPath(DestinationRoot, Record.Definition));
		UMT2ItemUseRecipeTemplate* RecipeDefaults = RecipeBlueprint && RecipeBlueprint->GeneratedClass
			? Cast<UMT2ItemUseRecipeTemplate>(RecipeBlueprint->GeneratedClass->GetDefaultObject()) : nullptr;
		if (!RecipeDefaults)
		{
			OutResult.Errors.Add(FString::Printf(
				TEXT("%d: recipe Blueprint is not based on UMT2ItemUseRecipeTemplate."), Record.Definition.Vnum));
			continue;
		}

		const auto ReadValue = [&Record](int32 Index) -> int32
		{
			return Record.Definition.Values.IsValidIndex(Index) ? Record.Definition.Values[Index] : 0;
		};
		FMT2ItemRecipeDefinition ImportedRecipe;
		ImportedRecipe.FirstIngredientCount = ReadValue(2);
		ImportedRecipe.SecondIngredientCount = ReadValue(4);
		ImportedRecipe.SuccessPercent = ReadValue(5);
		const int32 FirstIngredientVnum = ReadValue(1);
		const int32 SecondIngredientVnum = ReadValue(3);
		const int32 ResultVnum = ReadValue(0);
		bool bResolved = ImportedRecipe.FirstIngredientCount >= 0 &&
			ImportedRecipe.SecondIngredientCount >= 0 && ResultVnum > 0 &&
			ImportedRecipe.SuccessPercent >= 0 && ImportedRecipe.SuccessPercent <= 100;
		const auto ResolveTemplateClass = [&](int32 Vnum, const TCHAR* Role) -> TSubclassOf<UMT2ItemTemplate>
		{
			if (Vnum <= 0)
			{
				OutResult.Errors.Add(FString::Printf(
					TEXT("%d: recipe %s vnum %d is invalid."), Record.Definition.Vnum, Role, Vnum));
				return nullptr;
			}
			UBlueprint* ReferencedBlueprint = ResolveRewardBlueprint(Vnum);
			if (!ReferencedBlueprint || !ReferencedBlueprint->GeneratedClass ||
				!ReferencedBlueprint->GeneratedClass->IsChildOf(UMT2ItemTemplate::StaticClass()))
			{
				OutResult.Errors.Add(FString::Printf(
					TEXT("%d: recipe %s item %d has no imported Blueprint or matching VNUM range."),
					Record.Definition.Vnum, Role, Vnum));
				return nullptr;
			}
			return TSubclassOf<UMT2ItemTemplate>(ReferencedBlueprint->GeneratedClass);
		};
		if (ImportedRecipe.FirstIngredientCount > 0)
		{
			ImportedRecipe.FirstIngredientTemplate = ResolveTemplateClass(FirstIngredientVnum, TEXT("first ingredient"));
			bResolved &= ImportedRecipe.FirstIngredientTemplate != nullptr;
		}
		if (ImportedRecipe.SecondIngredientCount > 0)
		{
			ImportedRecipe.SecondIngredientTemplate = ResolveTemplateClass(SecondIngredientVnum, TEXT("second ingredient"));
			bResolved &= ImportedRecipe.SecondIngredientTemplate != nullptr;
		}
		ImportedRecipe.RequiredBottleTemplate = ResolveTemplateClass(50901, TEXT("required bottle"));
		ImportedRecipe.ResultItemTemplate = ResolveTemplateClass(ResultVnum, TEXT("result"));
		bResolved &= ImportedRecipe.RequiredBottleTemplate != nullptr &&
			ImportedRecipe.ResultItemTemplate != nullptr;
		if (!bResolved)
		{
			OutResult.Errors.Add(FString::Printf(
				TEXT("%d: recipe counts, success chance or item references are invalid; recipe data was not applied."),
				Record.Definition.Vnum));
			continue;
		}

		RecipeDefaults->Modify();
		RecipeDefaults->Recipe = MoveTemp(ImportedRecipe);
		FKismetEditorUtilities::CompileBlueprint(RecipeBlueprint);
		RecipeBlueprint->MarkPackageDirty();
		PackagesToSave.AddUnique(RecipeBlueprint->GetOutermost());
	}

	for (const FMT2ItemImportRecord& Record : Records)
	{
		const bool bRewardGroupItem = ResolveLegacyDirectUseClass(Record.Definition) == UMT2RewardGroupItemTemplate::StaticClass();
		if (!bRewardGroupItem && Record.Definition.ItemType != EMT2ItemType::TreasureBox && Record.Definition.ItemType != EMT2ItemType::GiftBox)
		{
			continue;
		}
		UBlueprint* CrateBlueprint = LoadObject<UBlueprint>(
			nullptr, *BuildBlueprintObjectPath(DestinationRoot, Record.Definition));
		UMT2ItemLootCrateTemplate* CrateDefaults = CrateBlueprint
			? Cast<UMT2ItemLootCrateTemplate>(CrateBlueprint->GeneratedClass->GetDefaultObject())
			: nullptr;
		UMT2RewardGroupItemTemplate* GroupDefaults = bRewardGroupItem && CrateBlueprint
			? Cast<UMT2RewardGroupItemTemplate>(CrateBlueprint->GeneratedClass->GetDefaultObject())
			: nullptr;
		if (!CrateDefaults && !GroupDefaults)
		{
			continue;
		}

		UBlueprint* LootBlueprint = CreateLootTableBlueprint(
			DestinationRoot, Record.Definition.Vnum, PackagesToSave);
		UMT2LootTable* LootDefaults = LootBlueprint && LootBlueprint->GeneratedClass
			? Cast<UMT2LootTable>(LootBlueprint->GeneratedClass->GetDefaultObject()) : nullptr;
		if (!LootDefaults)
		{
			OutResult.Errors.Add(FString::Printf(
				TEXT("%d: loot table Blueprint could not be created."), Record.Definition.Vnum));
			continue;
		}

		LootDefaults->Modify();
		LootDefaults->Rewards.Reset();
		for (const FMT2ImportedLootCrateReward& ImportedReward : Record.LootCrateRewards)
		{
			FMT2LootTableEntry Entry;
			Entry.Kind = ImportedReward.Kind;
			Entry.MinimumAmount = ImportedReward.Count;
			Entry.MaximumAmount = ImportedReward.Count;
			Entry.RollMode = Record.bLootCrateIndependentRolls
				? EMT2LootRollMode::IndependentChance : EMT2LootRollMode::WeightedGroup;
			Entry.ChancePercent = ImportedReward.Weight;
			Entry.Weight = ImportedReward.Weight;
			Entry.KillAverage = 1;
			Entry.RareAttributeChancePercent = ImportedReward.RarePercent;
			if (ImportedReward.Kind == EMT2LootCrateRewardKind::Mobs)
			{
				for (const int32 MobVnum : ImportedReward.MobVnums)
				{
					const TSoftClassPtr<AMT2Mob>* MobClass = VnumRegistry ? VnumRegistry->GetMobClasses().Find(MobVnum) : nullptr;
					if (MobClass) Entry.Mobs.Add(*MobClass);
					else OutResult.Errors.Add(FString::Printf(
						TEXT("%d: reward mob %d has no imported Blueprint."), Record.Definition.Vnum, MobVnum));
				}
			}
			if (ImportedReward.Kind != EMT2LootCrateRewardKind::Item)
			{
				LootDefaults->Rewards.Add(MoveTemp(Entry));
				continue;
			}
			// A filtered import normally contains only the selected loot crates. Reward items may already
			// exist in the project without being present in Records, so resolve their stable imported path
			// directly instead of incorrectly discarding every unselected reward.
			UBlueprint* RewardBlueprint = ResolveRewardBlueprint(ImportedReward.Vnum);
			if (!RewardBlueprint || !RewardBlueprint->GeneratedClass)
			{
				OutResult.Errors.Add(FString::Printf(
					TEXT("%d: reward item %d has no imported Blueprint or matching VNUM range."),
					Record.Definition.Vnum, ImportedReward.Vnum));
				continue;
			}

			Entry.ItemTemplate =
				TSubclassOf<UMT2ItemTemplate>(RewardBlueprint->GeneratedClass.Get());
			Entry.ItemVnum = ImportedReward.Vnum;
			Entry.ItemData.Count = static_cast<int32>(FMath::Clamp<int64>(
				ImportedReward.Count, 1, MAX_int32));
			LootDefaults->Rewards.Add(MoveTemp(Entry));
		}
		FKismetEditorUtilities::CompileBlueprint(LootBlueprint);
		LootBlueprint->MarkPackageDirty();

		const TSubclassOf<UMT2LootTable> LootClass(LootBlueprint->GeneratedClass.Get());
		if (GroupDefaults)
		{
			GroupDefaults->Modify();
			GroupDefaults->LootTable = LootClass;
		}
		else
		{
			CrateDefaults->Modify();
			CrateDefaults->LootTable = LootClass;
		}
		FKismetEditorUtilities::CompileBlueprint(CrateBlueprint);
		CrateBlueprint->MarkPackageDirty();
		PackagesToSave.AddUnique(CrateBlueprint->GetOutermost());
	}

	if (!PackagesToSave.IsEmpty())
	{
		TArray<UMT2ItemTemplate*> ImportedItems;
		for (const auto* Package : PackagesToSave)
		{
			ForEachObjectWithPackage(Package, [&ImportedItems](UObject* Object)
			{
				if (auto* Blueprint = Cast<UBlueprint>(Object); Blueprint && Blueprint->GeneratedClass &&
					Blueprint->GeneratedClass->IsChildOf(UMT2ItemTemplate::StaticClass()))
					ImportedItems.AddUnique(Blueprint->GeneratedClass->GetDefaultObject<UMT2ItemTemplate>());
				return true;
			}, false);
		}
		TArray<FString> ReferenceWarnings;
		ResolveMT2ItemReferences(ImportedItems, ReferenceWarnings, VnumRegistry);
		for (const auto& Warning : ReferenceWarnings) UE_LOG(LogTemp, Warning, TEXT("%s"), *Warning);
		UEditorLoadingAndSavingUtils::SavePackages(PackagesToSave, true);
	}
	return OutResult.Errors.IsEmpty();
}

FString FMT2ItemImportResult::BuildSummary() const
{
	return FString::Printf(
		TEXT("Item Blueprints: %d created, %d updated | Skipped: %d | Errors: %d"),
		ItemBlueprintsCreated, ItemBlueprintsUpdated, Skipped, Errors.Num());
}

UClass* FMT2ItemImporter::ResolveLegacyDirectUseClass(const FMT2ItemDefinition& Definition)
{
	if (Definition.ItemType == EMT2ItemType::Use && Definition.SubType.Use == EMT2UseSubType::Invisibility)
	{
		return UMT2ItemUseInvisibilityTemplate::StaticClass();
	}
	// The Silk Bundle is an ITEM_UNIQUE that is used and never worn.
	if (Definition.Vnum == 71049 && Definition.ItemType == EMT2ItemType::Unique) return UMT2PrivateShopItemTemplate::StaticClass();
	if (Definition.ItemType != EMT2ItemType::Use || Definition.SubType.Use != EMT2UseSubType::Special) return nullptr;
	switch (Definition.Vnum)
	{
	case 50200: return UMT2PrivateShopItemTemplate::StaticClass();
	case 50020: case 50021: case 50022: return UMT2ResourceRefillItemTemplate::StaticClass();
	case 27987: case 27996: return UMT2RandomRewardItemTemplate::StaticClass();
	case 71092: return UMT2PolymorphRemovalItemTemplate::StaticClass();
	case 50011: case 50023: case 50024: case 50025: case 50031: case 50032: return UMT2RewardGroupItemTemplate::StaticClass();
	case 50183: case 50216: return UMT2FestivalBonusItemTemplate::StaticClass();
	case 70201: case 70202: case 70203: case 70204: case 70205: case 70206: return UMT2HairDyeItemTemplate::StaticClass();
	case 50100: case 50101: case 50102: case 50103: case 50104: case 50105: case 50106: case 71013:
		return UMT2FireworkItemTemplate::StaticClass();
	case 50107: case 50108: case 27610: return UMT2TimedEffectItemTemplate::StaticClass();
	case 27989: case 76006: return UMT2MetinDetectorItemTemplate::StaticClass();
	case 50004: return UMT2TreasureDetectorItemTemplate::StaticClass();
	case 70014: return UMT2StatResetItemTemplate::StaticClass();
	case 50026: return UMT2StoredYangItemTemplate::StaticClass();
	case 70008: return UMT2WhiteFlagItemTemplate::StaticClass();
	case 70302: return UMT2WeddingRingItemTemplate::StaticClass();
	case 71107: return UMT2KarmaIncreaseItemTemplate::StaticClass();
	case 50060: return UMT2HorseTrainingBookItemTemplate::StaticClass();
	case 50061: case 50301: case 50302: case 50303: case 50304: case 50305: case 50306:
	case 50311: case 50312: case 50313: case 50314: case 50315: case 50316:
	case 50600: case 50902: case 50903: case 50904: return UMT2SkillTrainingBookItemTemplate::StaticClass();
	default: return nullptr;
	}
}

// Legacy char_item.cpp identifies reservoirs explicitly inside USE_SPECIAL.
bool FMT2ItemImporter::IsWornUniqueItem(const FMT2ItemDefinition& Definition)
{
	const int32 SubType = Definition.SubType.ToLegacy();
	return Definition.ItemType == EMT2ItemType::Unique && Definition.WearFlags != 0 && SubType != 2 && SubType != 3;
}

TOptional<EMT2AutoRecoveryResource> FMT2ItemImporter::ResolveLegacyAutoRecoveryResource(const FMT2ItemDefinition& Definition)
{
	if (Definition.ItemType != EMT2ItemType::Use || Definition.SubType.Use != EMT2UseSubType::Special)
	{
		return {};
	}

	switch (Definition.Vnum)
	{
	case 72723: case 72724: case 72725: case 72726: // Standard HP reservoirs.
	case 76021: case 76022: // Reward box HP aliases.
	case 79012: // Brazil HP alias.
		return EMT2AutoRecoveryResource::Health;
	case 72727: case 72728: case 72729: case 72730: // Standard MP reservoirs.
	case 76004: case 76005: // Reward box MP aliases.
	case 79013: // Brazil MP alias.
		return EMT2AutoRecoveryResource::Mana;
	default:
		return {};
	}
}

FString FMT2ItemImporter::BuildBlueprintObjectPath(const FString& DestinationRoot, const FMT2ItemDefinition& Definition)
{
	const FString Name = FString::Printf(TEXT("BP_Item_%05d"), Definition.Vnum);
	return NormalizeItemDestinationRoot(DestinationRoot) / UMT2PathSettings::Path(TEXT("Relative_Items_Blueprints")) / Name + TEXT(".") + Name;
}
