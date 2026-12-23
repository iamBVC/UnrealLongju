# Legacy item-template variant catalog

Task dependencies, ownership cleanup, validation criteria and the per-class completion checklist are tracked in the [Item Classes Implementation Plan and TODO Tracker](superpowers/plans/2026-10-20-item-implementation-todo.md).

The importer selects a native Unreal item-template class from each supported legacy ITEM_TYPE and ITEM_SUBTYPE pair. Each concrete subtype class has its own header and implementation. Specialized behavior families, such as bonus consumables and item actions, provide intermediate bases where needed; the catalog test checks the actual immediate parent.

This catalog is based on the legacy server common/enums.h and db/src/ProtoReader.cpp subtype-name tables. The importer uses parsed numeric subtype ordinals, retaining source-table aliases. Enum sentinels such as ARMOR_NUM_TYPES are not behavior variants. Item types with no legacy subtype table use their existing family template directly.

The classes below establish import and authoring identity; a header TODO marks behavior that still needs a focused legacy code-path port and tests. Existing bespoke behavior templates remain more-specific importer parents until their exact proto pairs are reconciled.

| Native class | Item type | Legacy subtype symbol | Raw subtype | Status |
|---|---|---|---:|---|
| UMT2ItemArmorBodyTemplate | Armor | ARMOR_BODY | 0 | Placeholder; behavior TODO |
| UMT2ItemArmorHeadTemplate | Armor | ARMOR_HEAD | 1 | Placeholder; behavior TODO |
| UMT2ItemArmorShieldTemplate | Armor | ARMOR_SHIELD | 2 | Placeholder; behavior TODO |
| UMT2ItemArmorWristTemplate | Armor | ARMOR_WRIST | 3 | Placeholder; behavior TODO |
| UMT2ItemArmorFootwearTemplate | Armor | ARMOR_FOOTS | 4 | Placeholder; behavior TODO |
| UMT2ItemArmorNeckTemplate | Armor | ARMOR_NECK | 5 | Placeholder; behavior TODO |
| UMT2ItemArmorEarTemplate | Armor | ARMOR_EAR | 6 | Placeholder; behavior TODO |
| UMT2ItemAutoUsePotionTemplate | AutoUse | AUTOUSE_POTION | 0 | Placeholder; behavior TODO |
| UMT2ItemAutoUseAbilityUpTemplate | AutoUse | AUTOUSE_ABILITY_UP | 1 | Placeholder; behavior TODO |
| UMT2ItemAutoUseBombTemplate | AutoUse | AUTOUSE_BOMB | 2 | Placeholder; behavior TODO |
| UMT2ItemAutoUseGoldTemplate | AutoUse | AUTOUSE_GOLD | 3 | Placeholder; behavior TODO |
| UMT2ItemAutoUseMoneybagTemplate | AutoUse | AUTOUSE_MONEYBAG | 4 | Placeholder; behavior TODO |
| UMT2ItemAutoUseTreasureBoxTemplate | AutoUse | AUTOUSE_TREASURE_BOX | 5 | Placeholder; behavior TODO |
| UMT2ItemCostumeBodyTemplate | Costume | COSTUME_BODY | 0 | Placeholder; behavior TODO |
| UMT2ItemCostumeHairTemplate | Costume | COSTUME_HAIR | 1 | Placeholder; behavior TODO |
| UMT2ItemDragonSoulSlot1Template | DragonSoul | DS_SLOT1 | 0 | Not used: the 25 stones of this type are `UMT2ItemDragonSoulTemplate`; `UMT2DragonSoulComponent` reads the type from the vnum. |
| UMT2ItemDragonSoulSlot2Template | DragonSoul | DS_SLOT2 | 1 | Not used: the 25 stones of this type are `UMT2ItemDragonSoulTemplate`; `UMT2DragonSoulComponent` reads the type from the vnum. |
| UMT2ItemDragonSoulSlot3Template | DragonSoul | DS_SLOT3 | 2 | Not used: the 25 stones of this type are `UMT2ItemDragonSoulTemplate`; `UMT2DragonSoulComponent` reads the type from the vnum. |
| UMT2ItemDragonSoulSlot4Template | DragonSoul | DS_SLOT4 | 3 | Not used: the 25 stones of this type are `UMT2ItemDragonSoulTemplate`; `UMT2DragonSoulComponent` reads the type from the vnum. |
| UMT2ItemDragonSoulSlot5Template | DragonSoul | DS_SLOT5 | 4 | Not used: the 25 stones of this type are `UMT2ItemDragonSoulTemplate`; `UMT2DragonSoulComponent` reads the type from the vnum. |
| UMT2ItemDragonSoulSlot6Template | DragonSoul | DS_SLOT6 | 5 | Not used: the 25 stones of this type are `UMT2ItemDragonSoulTemplate`; `UMT2DragonSoulComponent` reads the type from the vnum. |
| UMT2ItemExtractDragonSoulTemplate | Extract | EXTRACT_DRAGON_SOUL | 0 | 100100. Owns the bonus to the chance of taking a stone out of a set. |
| UMT2ItemExtractDragonHeartTemplate | Extract | EXTRACT_DRAGON_HEART | 1 | 100200. Turns a stone into a Dragon Heart. |
| UMT2ItemFishAliveTemplate | Fish | FISH_ALIVE | 0 | Placeholder; behavior TODO |
| UMT2ItemFishDeadTemplate | Fish | FISH_DEAD | 1 | Placeholder; behavior TODO |
| UMT2ItemLotteryTicketTemplate | Lottery | LOTTERY_TICKET | 0 | Placeholder; behavior TODO |
| UMT2ItemLotteryInstantTemplate | Lottery | LOTTERY_INSTANT | 1 | Placeholder; behavior TODO |
| UMT2ItemMaterialLeatherTemplate | Material | MATERIAL_LEATHER | 0 | Placeholder; behavior TODO |
| UMT2ItemMaterialBloodTemplate | Material | MATERIAL_BLOOD | 1 | Placeholder; behavior TODO |
| UMT2ItemMaterialRootTemplate | Material | MATERIAL_ROOT | 2 | Placeholder; behavior TODO |
| UMT2ItemMaterialNeedleTemplate | Material | MATERIAL_NEEDLE | 3 | Placeholder; behavior TODO |
| UMT2ItemMaterialJewelTemplate | Material | MATERIAL_JEWEL | 4 | Placeholder; behavior TODO |
| UMT2ItemMaterialDragonSoulRefineNormalTemplate | Material | MATERIAL_DS_REFINE_NORMAL | 5 | 100300. Raises the level of a stone. |
| UMT2ItemMaterialDragonSoulRefineBlessedTemplate | Material | MATERIAL_DS_REFINE_BLESSED | 6 | 100400. As 100300, with better chances and a higher fee. |
| UMT2ItemMaterialDragonSoulRefineHolyTemplate | Material | MATERIAL_DS_REFINE_HOLLY | 7 | 100500. As 100300, with the best chances and the highest fee. |
| UMT2ItemMetinNormalTemplate | Metin | METIN_NORMAL | 0 | Shared family behavior. `UMT2ItemMetinStoneTemplate` owns attachment eligibility, conflicts, chance and result. Required socket grade comes from VALUE2. |
| UMT2ItemMetinGoldTemplate | Metin | METIN_GOLD | 1 | Shared family behavior, as METIN_NORMAL. |
| UMT2ItemResourceFishboneTemplate | Resource | RESOURCE_FISHBONE | 0 | Placeholder; behavior TODO |
| UMT2ItemResourceWaterstonePieceTemplate | Resource | RESOURCE_WATERSTONEPIECE | 1 | Placeholder; behavior TODO |
| UMT2ItemResourceWaterstoneTemplate | Resource | RESOURCE_WATERSTONE | 2 | Placeholder; behavior TODO |
| UMT2ItemResourceBloodPearlTemplate | Resource | RESOURCE_BLOOD_PEARL | 3 | Placeholder; behavior TODO |
| UMT2ItemResourceBluePearlTemplate | Resource | RESOURCE_BLUE_PEARL | 4 | Placeholder; behavior TODO |
| UMT2ItemResourceWhitePearlTemplate | Resource | RESOURCE_WHITE_PEARL | 5 | Placeholder; behavior TODO |
| UMT2ItemResourceBucketTemplate | Resource | RESOURCE_BUCKET | 6 | Placeholder; behavior TODO |
| UMT2ItemResourceCrystalTemplate | Resource | RESOURCE_CRYSTAL | 7 | Placeholder; behavior TODO |
| UMT2ItemResourceGemTemplate | Resource | RESOURCE_GEM | 8 | Placeholder; behavior TODO |
| UMT2ItemResourceStoneTemplate | Resource | RESOURCE_STONE | 9 | Placeholder; behavior TODO |
| UMT2ItemResourceMetinTemplate | Resource | RESOURCE_METIN | 10 | Placeholder; behavior TODO |
| UMT2ItemResourceOreTemplate | Resource | RESOURCE_ORE | 11 | Placeholder; behavior TODO |
| UMT2ItemSpecialMapTemplate | Special | SPECIAL_MAP | 0 | Placeholder; behavior TODO |
| UMT2ItemSpecialKeyTemplate | Special | SPECIAL_KEY | 1 | Placeholder; behavior TODO |
| UMT2ItemSpecialDocumentTemplate | Special | SPECIAL_DOC | 2 | Placeholder; behavior TODO |
| UMT2ItemSpecialSpiritTemplate | Special | SPECIAL_SPIRIT | 3 | Placeholder; behavior TODO |
| UMT2ItemSpecialDragonSoulSlot1Template | SpecialDragonSoul | DS_SLOT1 | 0 | No item uses this type. |
| UMT2ItemSpecialDragonSoulSlot2Template | SpecialDragonSoul | DS_SLOT2 | 1 | No item uses this type. |
| UMT2ItemSpecialDragonSoulSlot3Template | SpecialDragonSoul | DS_SLOT3 | 2 | No item uses this type. |
| UMT2ItemSpecialDragonSoulSlot4Template | SpecialDragonSoul | DS_SLOT4 | 3 | No item uses this type. |
| UMT2ItemSpecialDragonSoulSlot5Template | SpecialDragonSoul | DS_SLOT5 | 4 | No item uses this type. |
| UMT2ItemSpecialDragonSoulSlot6Template | SpecialDragonSoul | DS_SLOT6 | 5 | No item uses this type. |
| UMT2ItemToolFishingRodTemplate | Tool | TOOL_FISHING_ROD | 0 | Placeholder; behavior TODO |
| UMT2ItemUniqueNoneTemplate | Unique | UNIQUE_NONE | 0 | Effects and lifetimes owned by UMT2ItemUniqueTemplate |
| UMT2ItemUniqueBookTemplate | Unique | UNIQUE_BOOK | 1 | Placeholder; behavior TODO |
| UMT2ItemUniqueSpecialRideTemplate | Unique | UNIQUE_SPECIAL_RIDE | 2 | Implemented: ride seals |
| UMT2ItemUniqueSpecialMountRideTemplate | Unique | UNIQUE_3 (legacy enum value UNIQUE_SPECIAL_MOUNT_RIDE) | 3 | Placeholder; behavior TODO |
| UMT2ItemUniqueLegacySubtype4Template | Unique | UNIQUE_4 | 4 | Placeholder; behavior TODO |
| UMT2ItemUniqueLegacySubtype5Template | Unique | UNIQUE_5 | 5 | Placeholder; behavior TODO |
| UMT2ItemUniqueLegacySubtype6Template | Unique | UNIQUE_6 | 6 | Placeholder; behavior TODO |
| UMT2ItemUniqueLegacySubtype7Template | Unique | UNIQUE_7 | 7 | Placeholder; behavior TODO |
| UMT2ItemUniqueLegacySubtype8Template | Unique | UNIQUE_8 | 8 | Placeholder; behavior TODO |
| UMT2ItemUniqueLegacySubtype9Template | Unique | UNIQUE_9 | 9 | Placeholder; behavior TODO |
| UMT2ItemUniqueSpecialUseTemplate | Unique | USE_SPECIAL accepted in ITEM_UNIQUE table | 10 | No native action. 71049 uses `UMT2PrivateShopItemTemplate`; 72007-72009 are legacy no-ops. |
| UMT2ItemUsePotionTemplate | Use | USE_POTION | 0 | Owns queued recovery eligibility, full pool addition, configurable capped Potion Effect Bonus, integer scaling, pool merging and consumption decision. Shared flat fields are recovery-family-owned. The shared one-second processor drains integer chunks from whole-point maxima; defaults are 7% HP/MP, with 9% HP for YMIR. Config-loaded rates are bounded to 1–100%. Contextual arena/dungeon/war hooks remain OWN-02S. |
| UMT2ItemUseTalismanTemplate | Use | USE_TALISMAN | 1 | Implemented |
| UMT2ItemUseTuningTemplate | Use | USE_TUNING | 2 | Implemented by UMT2ItemRefinementScrollTemplate |
| UMT2ItemUseMoveTemplate | Use | USE_MOVE | 3 | Verified legacy no-op: `UseItemEx` breaks without an action. |
| UMT2ItemUseTreasureBoxTemplate | Use | USE_TREASURE_BOX | 4 | Verified legacy no-op: `UseItemEx` breaks without an action. Openable boxes use other item types. |
| UMT2ItemUseMoneybagTemplate | Use | USE_MONEYBAG | 5 | Verified legacy no-op: `UseItemEx` breaks without an action. |
| UMT2ItemUseBaitTemplate | Use | USE_BAIT | 6 | Implemented as a native item action; imports Value0 into subtype-owned BaitPower, requires an equipped rod and no active fishing attempt, replaces rod bait, and consumes one bait. |
| UMT2ItemUseAbilityUpTemplate | Use | USE_ABILITY_UP | 7 | Owns bonus, duration and application. Nine standard applies refresh by identity and clear on death; legacy speed flags preserved. Item-origin saved effects normalize through the template without resetting magnitude/time. Contextual dungeon/war hooks remain OWN-02S. |
| UMT2ItemUseAffectTemplate | Use | USE_AFFECT | 8 | Owns affect identity, bonus and duration. Duplicate identity/apply rejects; distinct applies coexist. Legacy death exemptions retained. PC-bang eligibility remains SYS-04; restricted items reject pending the service. |
| UMT2ItemUseCreateStoneTemplate | Use | USE_CREATE_STONE | 9 | Uniformly selects one imported stone variant through typed template references; legacy VNUM-range offsets are explicit; source is consumed only when result delivery succeeds. |
| UMT2ItemUseSpecialTemplate | Use | USE_SPECIAL | 10 | Shared parent with no native action. Items with known behavior use dedicated classes; the rest are listed under C-096 in the implementation tracker. |
| UMT2ItemUsePotionNoDelayTemplate | Use | USE_POTION_NODELAY | 11 | Class-owned instant recovery: flat Potion Effect Bonus, independent percent recovery, ordered integer truncation and full-resource rejection. Percent fields live here; 28 imported assets use this parent. Arena/bottle/dungeon/war integration remains OWN-02S. |
| UMT2ItemUseClearTemplate | Use | USE_CLEAR | 12 | Class-owned cleanse consumes once even with no harmful affects. Shared component removes poison/fire/stun/slow and configured Tusok, preserving buffs. Imported cleanse and real inventory consumption verified. |
| UMT2ItemUseInvisibilityTemplate | Use | USE_INVISIBILITY | 13 | Derives from `UMT2TimedEffectItemTemplate`: 300 seconds of invisibility, restarted by another use. 27877 and 72305. See "Invisibility" in `ItemBehavior.md`. |
| UMT2ItemUseDetachmentTemplate | Use | USE_DETACHMENT | 14 | Class-owned: returns every stone from refineable weapons/armor and leaves those sockets broken. Imported 25100 uses the `UMT2ItemMetinRemovalTemplate` override below. |
| UMT2ItemUseBucketTemplate | Use | USE_BUCKET | 15 | Verified legacy no-op: enum and parser name only, no server branch or quest reference to 90001. |
| UMT2ItemUsePotionContinueTemplate | Use | USE_POTION_CONTINUE | 16 | Class-owned fixed HP/MP recovery and duration; HP priority, same-resource refresh, full-resource consumption, expiry/death. Importer writes dedicated recovery duration. The shared one-second effect processor cadence is covered by OWN-02D; contextual dungeon/war hooks remain OWN-02S. |
| UMT2ItemUseCleanSocketTemplate | Use | USE_CLEAN_SOCKET | 17 | Class-owned: removes broken stones, moves remaining contents forward in order and reopens the freed sockets. Imported 39027 and 71083 use `UMT2ItemSocketCleanerTemplate`. |
| UMT2ItemUseChangeAttributeTemplate | Use | USE_CHANGE_ATTRIBUTE | 18 | Class-owned normal reroll; beginner items use the specialized override below. Typed-zero slots preserved; one-slot addon items regenerate the nonzero pair. Shared cooldowns, other distributions and broader integration remain pending (OWN-01). |
| UMT2ItemUseAddAttributeTemplate | Use | USE_ADD_ATTRIBUTE | 19 | Class-owned addition policy; standard item 71085 tested. Per-slot chances, prototype-apply exclusion and failure consumption implemented. Typed-zero attributes occupy slots and exclude duplicate types. Beginner variants use the specialized override below; broader integration remains pending (OWN-01). |
| UMT2ItemUseAddAccessorySocketTemplate | Use | USE_ADD_ACCESSORY_SOCKET | 20 | Placeholder; behavior TODO |
| UMT2ItemUsePutIntoAccessorySocketTemplate | Use | USE_PUT_INTO_ACCESSORY_SOCKET | 21 | Placeholder; behavior TODO |
| UMT2ItemUseAddAttribute2Template | Use | USE_ADD_ATTRIBUTE2 | 22 | Class-owned fifth-attribute policy; item 70024 tested. Requires four normal attributes by default, including typed-zero slots; configured fifth-slot chance and consume-on-failure implemented. Broader integration remains pending (OWN-01). |
| UMT2ItemUseRecipeTemplate | Use | USE_RECIPE | 23 | Atomic legacy transaction using typed ingredient, bottle and result references; failed rolls consume ingredients and bottle, recipe item remains. |
| UMT2ItemUseChangeAttribute2Template | Use | USE_CHANGE_ATTRIBUTE2 | 24 | Placeholder; behavior TODO |
| UMT2ItemUseBindTemplate | Use | USE_BIND | 25 | Verified legacy no-op: enum and parser name only. The reference server has no item binding. |
| UMT2ItemUseUnbindTemplate | Use | USE_UNBIND | 26 | Verified legacy no-op: enum and parser name only. The reference server has no item binding. |
| UMT2ItemUseTimeChargePercentTemplate | Use | USE_TIME_CHARGE_PER | 27 | 100000 and 100001. Restore a percentage of the full duration of a Dragon Soul. |
| UMT2ItemUseTimeChargeFixedTemplate | Use | USE_TIME_CHARGE_FIX | 28 | 100002. Restores 30000 seconds of a Dragon Soul. |
| UMT2ItemUsePutIntoBeltSocketTemplate | Use | USE_PUT_INTO_BELT_SOCKET | 29 | Placeholder; behavior TODO |
| UMT2ItemUsePutIntoRingSocketTemplate | Use | USE_PUT_INTO_RING_SOCKET | 30 | Verified legacy no-op: listed in the item-on-target group, with no inner branch. |
| UMT2ItemWeaponSwordTemplate | Weapon | WEAPON_SWORD | 0 | Placeholder; behavior TODO |
| UMT2ItemWeaponDaggerTemplate | Weapon | WEAPON_DAGGER | 1 | Placeholder; behavior TODO |
| UMT2ItemWeaponBowTemplate | Weapon | WEAPON_BOW | 2 | Placeholder; behavior TODO |
| UMT2ItemWeaponTwoHandedTemplate | Weapon | WEAPON_TWO_HANDED | 3 | Placeholder; behavior TODO |
| UMT2ItemWeaponBellTemplate | Weapon | WEAPON_BELL | 4 | Placeholder; behavior TODO |
| UMT2ItemWeaponFanTemplate | Weapon | WEAPON_FAN | 5 | Placeholder; behavior TODO |
| UMT2ItemWeaponArrowTemplate | Weapon | WEAPON_ARROW | 6 | Placeholder; behavior TODO |
| UMT2ItemWeaponMountSpearTemplate | Weapon | WEAPON_MOUNT_SPEAR | 7 | Placeholder; behavior TODO |

## Content-specific bonus-item overrides

These are specific classes for content variants, not additional legacy subtype ordinals.

| Native class | Parent | Imported items | Current policy / remaining work |
| --- | --- | --- | --- |
| UMT2ItemBeginnerBonusAdditionTemplate | UMT2ItemUseAddAttributeTemplate | 71152, 76024 | Weapon/body-only; all target level requirements must be within the configured cap (default 40). Ordinary addition chance/transaction inherited. Shared addon slot audit remains pending. |
| UMT2ItemBeginnerBonusRerollTemplate | UMT2ItemUseChangeAttributeTemplate | 71151, 76023 | Same target restriction; ordinary reroll/count/rare preservation inherited. Shared reroll cooldown and addon audits remain pending. |
| UMT2ItemLevelChestBonusRerollTemplate | UMT2ItemUseChangeAttributeTemplate | 76014 (Enchant Item (b)) | Own configurable 0/10/50/39/1 value-level policy; ordinary equipment eligibility/count/rare handling inherited, no beginner cap. Shared cooldown and addon audits remain pending. |
| UMT2ItemUseDewTemplate | UMT2ItemUseAbilityUpTemplate | Ability-up items in legacy 50801–50820 (six imported) | Europe-free affect identity, rejects duplicate apply, permits different bonuses, survives death and also supports magic resistance. Variant decoding stays in the importer. |

## Metin socket items

| Native class | Parent | Imported items | Current policy |
| --- | --- | --- | --- |
| UMT2ItemMetinSocketActionTemplate | UMT2ItemUseTemplate | None (abstract) | Contract for items that change a target's Metin sockets. Plans the new sockets and returned stones; Inventory performs the transaction. |
| UMT2ItemMetinRemovalTemplate | UMT2ItemUseDetachmentTemplate | 25100 (all stones), 71109 (last stone) | `RemovalMode` selects the policy. The single mode reopens the socket and does not require a refineable target. |
| UMT2ItemSocketCleanerTemplate | UMT2ItemUseCleanSocketTemplate | 39027, 71083 | Inherits the USE_CLEAN_SOCKET policy. |

## Recovery data family

Recovery-only common data lives in abstract `UMT2ItemRecoveryTemplate`, with a dedicated
header/implementation. Queued, instant and continuing potion classes inherit its flat quantities;
unrelated use classes do not. Queued pools use the shared one-second status-effect processor and
integer max-resource drain; standard settings are 7% HP/MP and YMIR HP is configured at 9%.
Legacy type/subtype coverage remains 110 pairs.

## Automatic recovery reservoirs

`UMT2ItemAutoRecoveryTemplate` owns use eligibility and pending-aware HP/MP pool transfer.
Inventory retains finite instance capacity and stack/switch/timer transactions. Generation grants
initial capacity; processing and restore do not refill it. Restored state is deduplicated and its
visible status markers rebuilt. OWN-04A covers this core; OWN-04B retains special X max-resource
bonuses, arena restrictions and effect visuals. Import routing recognizes the 14 legacy reservoir
IDs and assigns HP or MP explicitly. The existing MP aliases 76004 and 76005 have been migrated.

## Damage-addon generation

Addon equipment creation and normal bonus rerolls reuse the shared damage-addon generator.
It appends only nonzero average/skill-damage values, retaining signed nonzero results;
rerolls fill remaining normal slots through the owning reroll template's configured pool.
Skill rolls use the legacy add-0.5-then-truncate rule before clamping, including negative
values; average damage derives from that quantized result. A one-slot addon reroll can expand
to two nonzero addon entries. Existing typed-zero bonuses retain occupancy and duplicate
exclusion, and survive player JSON and family-state serialization without contributing stats.

## Rare bonus consumables

Rare consumables `UMT2ItemUseAddRareBonusTemplate` (71051) and
`UMT2ItemUseChangeRareBonusesTemplate` (71052) own uniform eligible-type selection;
normal `SelectionWeight` does not affect them. Shared staging, value-level settings and
Inventory commits remain reused. Their regional eligibility and broader integration audits
remain pending under OWN-01E2/F.

## Legacy parser edge cases

- ITEM_UNIQUE accepts ordinals 0–10 from its parser table, including placeholder aliases UNIQUE_4 through UNIQUE_9 and USE_SPECIAL. They remain distinct variants; undocumented behavior is not inferred.
- Legacy ordinal 3 is represented by the server enum as UNIQUE_SPECIAL_MOUNT_RIDE, while the parser token is UNIQUE_3. The native variant uses the server enum meaning and documents the mismatch.
- ARMOR_NUM_TYPES is a parser-array sentinel, not an armor behavior class, and remains rejected.
- Subtype ordinals are scoped to their item family; they are never shared across families.

