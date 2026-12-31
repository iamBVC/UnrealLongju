# Item behavior and legacy parity

## Runtime model

Imported item Blueprints inherit from dedicated native family classes under `Items/Templates`
and `Items/Use`; `MT2ItemTemplate.h` contains only the shared base. A class
mapping alone does not establish working gameplay: right-click use, drag-to-apply, equipping,
per-instance generation, persistence and tooltips must all implement the corresponding behavior.
The server validates and performs inventory transactions. Clients request actions and display results.

Legacy `ITEM_TYPE_*` and `USE_*` declarations include unused entries. `AUTOUSE`, `MATERIAL`,
`SPECIAL`, `TOOL` and `LOTTERY` have no generic right-click operation in `CHARACTER::UseItemEx`;
their real behavior belongs to specific content, quests or another system. Assigning an invented
generic consume action would break parity.

## Coverage and dependencies

| Family or subtype group | Current behavior / work required |
| --- | --- |
| Weapons, armor, unique equipment, costumes, rings, belts, totems | Equipment/stat/visual foundation exists. Unique-item effects and item lifetimes are implemented. Audit family-specific wear restrictions and belt inventory rules. |
| Metin stones, accessory materials | Metin attachment, removal and cleaning are owned by their item classes. Accessory wear systems exist; audit their ownership and remaining drag-to-apply subtypes. |
| Recovery potions, speed potions, timed affects, auto recovery | Ability-up supports the nine legacy stat applies with refresh semantics. Continuous HP/SP recovery uses fixed per-second amounts for the full duration, including time spent at full resources. Cleansing removes poison, fire, stun, slow and configured skill debuffs. |
| Quest items and quest-specific special items | Quest item-use/give/socket dispatch exists. Check individual imported scripts rather than implementing a second competing handler. |
| Skill books, horse books, horse care, mount items, hair looks, mob lure | Dedicated runtime handlers exist. Verify item-specific conditions against legacy content. |
| Fishing rods, bait, fish, pickaxes, raw/refined ores | Fishing/mining/refining/accessory foundations exist. `USE_BAIT` imports legacy `Value0` as the bait item's own `BaitPower`; server use requires an equipped rod and an idle fishing attempt, replaces the rod's current bait, and consumes exactly one bait. Live fish have table-driven opening outcomes; live/dead fish can be given to a campfire to roast the entire stack. |
| Gift boxes, treasure boxes/keys | Native reward/crate/key transactions exist. Audit special non-item crate rewards and content groups. |
| Blend items | `blend.txt` supplies independent weighted magnitude/duration rolls. Instance sockets persist and appear in tooltips. Duplicate APPLY affects are rejected. Energy amplifies random equipment attributes, with separate eligible slots for energy and costume-attribute effects. |
| Polymorph balls and practice books | Dedicated item handlers and a transformation system exist, including mob presentation and configured combat scaling. Balls and books retain separate use policies. Complete eligibility, consumption, persistence and network parity audits remain tracked in the item implementation plan. |
| Skill-forget items | Legacy skill-level downgrade is implemented with per-item selected skills, eligibility rules and separate combat/sub-skill/horse refund pools. |
| Talisman/recall items | Implemented; see "Teleport scrolls". |
| Ride seals and quest mount items | Implemented; see "Ride seals". |
| Invisibility items | Implemented; see "Invisibility". |
| Wedding Ring, couple jewels, Lovebird Feathers | Implemented; see "Marriage". |
| Emotion Masks, Language Rings | Implemented; see "Emotions" and "Language Rings". |
| Binding/unbinding items | Declared by the original server but never implemented there, and no such item is imported. Intentionally inert. |
| Dragon Soul and special Dragon Soul | Implemented; see "Dragon Souls". No item uses the special Dragon Soul type. |
| Extract / time-charge items and Dragon Soul refining materials | Implemented; see "Dragon Souls". |
| Recipe items | Implemented from the legacy `USE_RECIPE` values: ingredient and bottle requirements, result, and success chance are imported as named fields with typed item-class references. The server atomically validates and consumes required inputs; failed rolls still consume ingredients and one bottle, successful rolls grant one result, and the recipe item itself is retained. Missing inputs or no result capacity leave inventory unchanged. |
| Create-stone / remaining special-use items | `USE_CREATE_STONE` now grants one uniformly selected item from the legacy result range using typed item-class references, and consumes the source only when the server can atomically place the result. Other special-use variants still need explicit parameters and complete transactions where legacy behavior exists; retain legacy no-op entries where the original server has no behavior. |
| Yang, secondary coins | Currency acquisition and shop/payment behavior; no arbitrary right-click conversion. |
| None, container, material, resource, special, tool, lottery, auto-use | Preserve family identity. Resolve actual per-item behavior through the content's supported system/quest; unused enum names are not missing consumable actions. |

## Implementation order

1. Audit recipe and create-stone edge cases against the complete imported proto set; implement remaining targeted-item transactions.
2. Audit the implemented transformation system.
3. Finish the belt inventory audit and per-item quest/content checks. Keep
   unavailable/unused content explicit.

## Normal bonus-addition items

Standard addition item 71085 and fifth-attribute item 70024 own their policies in
`UMT2ItemUseAddAttributeTemplate` and `UMT2ItemUseAddAttribute2Template`. Inventory performs
the authoritative staged transaction and notifications. By default, the first item adds up to
four normal attributes; the second requires four and attempts the fifth. Success chances by
destination slot are 100%, 80%, 60%, 50%, 30%, matching legacy `aiItemAttributeAddPercent`.
Edit the five named percentages under Project Settings → Game → MT2 Item Bonuses → Rules →
Normal Bonus Addition. The settings use `NormalBonusAdditionChances` with separate
`FirstAttributeSuccessPercent` through `FifthAttributeSuccessPercent` fields; custom config
overrides must use these named fields.

A valid attempted addition consumes one source item on success or failure. Failure leaves the
target unchanged. Ineligible targets, missing eligible definitions, empty value distributions,
death and trading reject without consumption. Normal attributes cannot duplicate prototype
applies or another normal attribute; rare attributes retain their independent duplicate set.
Normal and rare value-level weight arrays are ordered: repeated entries, including zeroes,
must use Unreal config's `.` array-add syntax after an explicit clear, not unique-add `+`.

Rare addition 71051 and reroll 71052 use their dedicated `UseAddRareBonus` and
`UseChangeRareBonuses` templates. Both choose uniformly among eligible rare types, matching
legacy `CItem::AddRareAttribute`; `SelectionWeight` affects normal types only. A zero rare
definition weight does not disable that definition: exclude an equipment family with its
eligibility flags or maximum-level map instead. Rare types cannot repeat another rare type,
but may match normal/prototype applies. Value levels remain independently configurable in
`RareValueLevelWeights` (level five by default), capped by each equipment-family maximum.
Invalid pools/distributions reject without consumption; an incomplete reroll restores the
original attributes. Successful use consumes one item. Regional availability is a separate
pending parity check, not inferred from selection behavior.

Beginner addition items 71152/76024 use `UMT2ItemBeginnerBonusAdditionTemplate`; beginner
reroll items 71151/76023 use `UMT2ItemBeginnerBonusRerollTemplate`. Each has a dedicated
header/implementation and inherits its ordinary addition/reroll policy. They accept only
weapons or body armor. Every level requirement on the target must be at or below
`BeginnerBonusMaximumRequiredLevel` (40 by default), editable under Game → MT2 Item Bonuses →
Rules → Beginner Bonus Items. This checks the equipment requirement, not the player's level;
equipment without a level requirement is eligible. Rejected use preserves both items.

The importer decodes these source IDs into native classes; gameplay does not check numeric
item IDs. To refresh only their four Blueprints with existing source/destination settings, run
`UnrealEditor-Cmd.exe UnrealLongju.uproject -run=MT2ConfigureItemBehaviors -BeginnerBonusesOnly -unattended -NullRHI`.
`-Preview` discovers and validates the selected records without saving.

Enchant Item (b), 76014, uses `UMT2ItemLevelChestBonusRerollTemplate`. It is a level-chest
variant, not a beginner-only item: it accepts the ordinary reroll equipment families without
the beginner level cap. Its value-level weights are 0/10/50/39/1, matching the legacy special
case, instead of the ordinary 0/10/40/35/15 distribution. Configure these under Game →
MT2 Item Bonuses → Rules → Level Chest Reroll. Weights address value levels one through five
and are capped by each bonus definition's supported level for the equipment family.

The concrete class chooses its probability policy; the ordinary reroll class preserves the
normal attribute count and rare attributes, while Inventory owns validation, consumption and
notifications. Existing proto anti-flags retain this item's trade restrictions. No new runtime
binding state, item-ID dispatch, save format or RPC is introduced. To refresh only this asset,
use `-run=MT2ImportItems -OnlyVnum=76014` with the existing configured import paths.

This is a bounded parity pass, not completion of every bonus item: shared reroll cooldowns,
other special distributions and rare-region rules still
require the checks in OWN-01 of the implementation tracker.

Damage-addon generation stores only nonzero average/skill-damage results, matching the
legacy `ApplyAddonTo` → `AddAttribute` path. This applies to new addon equipment and normal
rerolls. A zero result does not allocate a generated bonus entry; the reroller fills remaining
normal slots from its configured pool while preserving rare attributes. On addon equipment,
even a single existing normal slot regenerates the addon; two nonzero results can expand it
to two normal slots, matching legacy behavior. Negative nonzero values
are retained. If the available pool cannot complete the reroll, the transaction rejects and
restores the original item without consumption. Skill damage adds 0.5 to the Gaussian roll,
truncates toward zero, then clamps to the configured bounds, matching legacy signed
quantization. Average damage uses that quantized skill value. All formula parameters remain
configurable. Existing bonuses with a non-None type occupy a slot and exclude duplicate
types even when their value is zero. They contribute no stats, but their type/value/kind
survive family-state serialization and player JSON save/load. No saved-item migration is
performed, and previously lost records cannot be reconstructed.

## Metin stones, removal scrolls and socket cleaners

`UMT2ItemMetinStoneTemplate` owns attachment. Body armor needs the body wear flag on both items,
and weapons need the weapon flag on the stone; other targets reject. A stone cannot share an item
with another stone of its conflict family. It uses the first open socket of sufficient grade.
`AttachmentSuccessPercent` is 30 by default, and a failure leaves a broken stone in that socket.
Success and failure both consume the stone.

| Item | Class | Result |
| --- | --- | --- |
| 25100 | `UMT2ItemMetinRemovalTemplate`, `AllStones` | Returns every stone and leaves broken sockets. The target must be refineable. |
| 71109 | `UMT2ItemMetinRemovalTemplate`, `SingleStone` | Returns the last stone and reopens its socket. |
| 39027, 71083 | `UMT2ItemSocketCleanerTemplate` | Removes broken stones and moves the remaining contents forward in order. Open sockets keep their place. |

These items share the `UMT2ItemMetinSocketActionTemplate` contract. The class plans the new
sockets and the stones to return. Inventory checks authority, death, trade and the item snapshots
confirmed by the player, then delivers the stones, commits and consumes one item. Stones that do
not fit are dropped with ownership. A stone without a definition rejects and restores everything.
Both drag-and-drop and click-to-carry open the confirmation dialog.

Two behaviors deliberately differ from the original server. A gold socket stays gold after
removal or cleaning, where the original turns it silver. Accessories reject removal, because
their legacy sockets hold wear data rather than stones.

`BrokenMetinStoneTemplate` in Project Settings identifies the broken stone. The importer uses
`SingleMetinRemovalItemTemplate` to assign the single-stone mode; reimport the item after changing
it. `-run=MT2ConfigureItemBehaviors -MetinSocketItemsOnly` reimports the four items and keeps their
ground meshes. Older Blueprints on a generic parent no longer act on sockets until refreshed.

## Refinement scrolls

`UMT2ItemRefinementScrollTemplate` covers every imported `USE_TUNING` item. A scroll is dropped on an
item in the bag; the recipe's Yang and materials are still needed, and one scroll is used either way.
The chances are listed from +0 to +8.

| Items | Success chance | Levels | On failure |
| --- | --- | --- | --- |
| 25040, 72301, 76016, 90013 Blessing Scroll | The recipe's | All | One level lower, never below +0 |
| 25041, 39001 Magic Stone | The recipe's | All, and +9 weapons that turn into another one | Item unchanged |
| 39022, 71032, 72314, 76009 Dragon Scroll | 100, 75, 65, 55, 45, 40, 35, 25, 20% | All | One level lower |
| 39007, 70039, 72309 Blacksmith Handbook | 100, 100, 90, 80, 70, 60, 50, 30, 20% | All | One level lower |
| 39014, 71021 Scroll of War | 100% | +0 to +3 | Cannot fail |
| 70027, 72306 Blacksmith's Memo | 100% | Only +4 | Cannot fail |
| 70028, 72307 Wise Man's Memo | 100% | Only +5 | Cannot fail |

The Magic Stone follows what the original server does: its table lookup has no entry for this scroll, so
the chance stays the recipe's, although the item text promises a better one. The text agrees that
the item is neither destroyed nor lowered. The Blessing Scroll used to add 10% in Unreal; the original
gives no bonus, so `AdditionalSuccessPercent` is now 0 by default.

Refining, at the blacksmith too, removes broken stones when the item changes level, and is refused
while dead or trading. The original's BDRAGON scroll (`Value0` 6) has no item in the source data.
`-run=MT2ConfigureItemBehaviors -RefinementScrollsOnly` refreshes these 19 Blueprints.

## Teleport scrolls

`UMT2ItemUseTalismanTemplate` covers every imported `USE_TALISMAN` item. `Kind` comes from `Value0`.

| Items | Kind | First use | Second use |
| --- | --- | --- | --- |
| 22000, 22001 | Town | Remembers the position and goes to the current map's town point | Goes back and is used up, at no HP cost |
| 22010, 22011, 22020, 22030, 39043 | Location | Remembers the position, without travelling | Goes there, on any map, and is used up |
| 22040, 22050 | None | Nothing, as in the original server | |

- Every use needs 30% of maximum HP. A teleport spends that amount, but never below 10% of the maximum.
- One scroll of a stack is marked and moved to a slot of its own; without room the use is refused.
- Positions on another empire's maps cannot be remembered, and such a mark is erased when used.
- Inside a dungeon a town scroll still goes to town, unmarked and not used up; a location scroll is refused.
- Destinations closer than 50 metres are refused, as are uses while stunned, dead, trading or changing map.
- `TeleportScrollBlockedMaps` and `TeleportScrollMapLevels` in the gameplay settings hold the maps where
  scrolls do not work and the level 90 requirement of maps 301 to 304.

The mark is kept in sockets 0 and 1 as legacy global coordinates, so it is saved with the item. The tooltip
shows the map and position. Quest warps and scrolls share `MT2PlayerTravel`. A transfer to another map server
saves the character at once, so the scroll and the HP are spent first and given back if it is refused.

Differences from the original: the blocked maps apply to all scrolls, not only to 22000, 22010, 22011 and
22020; 22011 and 22020 work, while the original always finds them too close to the destination; the
ten-second wait after shops, trades and refining is not ported (the one after opening the storeroom is).
`-run=MT2ConfigureItemBehaviors -TeleportScrollsOnly` refreshes these 9 Blueprints.

## Ride seals

`UMT2ItemUniqueSpecialRideTemplate` covers the 21 `UNIQUE_SPECIAL_RIDE` seals. Wearing one means riding:
the mount comes when the seal is put on, or when a character that wears it logs in, and goes when it is
taken off or wears out.

| Items | Mount | While riding | Wear time |
| --- | --- | --- | --- |
| 71124 | 20114 | 30% more experience | 40 hours |
| 71125 | 20115 | 20% against monsters | 20 days |
| 71126, 71127 | 20116, 20117 | 10% critical hits | 20 days |
| 71128 | 20118 | 10 `MALL_DEFBONUS` | 20 days |
| 71131 to 71134 | 20119 | 60 movement speed | 7.5, 15, 30, 60 days |
| 71137 to 71142 | 20120 to 20125 | 30% more experience | 20 days |
| 71161, 71164, 71165, 71166, 71171, 71172 | 20219 to 20222, 20227, 20226 | 60 movement speed | 3 hours |

- A seal is refused while riding, transformed, stunned or dead, and on `SpecialMountBlockedMaps` (112).
- Getting off puts the seal back in the bag. Without room the player keeps riding.
- Death ends the ride and takes the seal off; with a full bag it stays worn, on foot.
- Ctrl+G gets off any mount. On foot it rides, in order: a seal already worn, the called horse, the first
  usable seal or mount item in the bag.

`UMT2MountItemTemplate` covers the 113 mounts that are used instead of worn: 71114 to 71121 and 52001 to
52105. They now grant the bonus of their quest table. `UMT2MountDefinition` holds what belongs to the
mount: extra movement speed, extra experience, attacks and horse skills. The mounts that grow come in three
grades: the first cannot attack, and only the third allows horse skills, for riders with a military horse.

Differences from the original: its item data lacks the flag that starts the seals' quest, so by the letter
the server would never mount the player; the intended behavior is ported. The wait of 1.5 seconds after an
attack before changing equipment is not ported. The imported ride quests no longer run for these items.
`-run=MT2ConfigureItemBehaviors -RideSealsOnly` refreshes these 134 Blueprints and their mounts.

## Dragon Souls

`UMT2DragonSoulComponent` on the player owns the stones: a bag of 6 types x 5 grades x 32 cells, two
sets of six slots, refinement and extraction. The code is in `Source/Metin2/Items/DragonSoul`. Every
number of the original `dragon_soul_table.txt` is in Project Settings > Metin2 > Dragon Souls.

A stone's vnum is `(11 + type) * 10000 + grade * 1000 + step * 100 + strength * 10`. Only strength 0
has a Blueprint; the other strengths resolve to it, so read type, grade, step and strength from the
slot's vnum with `FMT2DragonSoulKey`, never from the template.

| Rule | Behavior |
| --- | --- |
| Qualification | Effect 540, given by the quest `dragon_soul`. Without it stones cannot be received and crates 50255-50260 and 51501-51999 do not open. |
| New stone | Gets its attributes and full time when it enters a bag. The grade decides how many attributes, the grade, step and strength how large they are. |
| Sets | A slot takes one type. Only one set is active (effect 541 or 542, saved with the others). Its stones add their attributes and lose time; all other stones rest. |
| No time left | The stone stays in its slot without effect. When no stone of the active set has time, the set is switched off. |
| Taking a stone out | Succeeds with the grade's chance; 100100 raises it by a tenth. A broken stone leaves 30270. |
| Heart (100200) | Destroys a stone in the bag and gives 100000 with a random share of a full duration, or nothing. |
| Charging | 100000 and 100001 add a percentage of the full duration, 100002 adds 30000 seconds, up to the full duration. |
| Class / clarity | Several equal stones and Yang give one new stone, which can also be worse. Class ignores the clarity of the stones and gives the lowest one. |
| Level | One bean (100300, 100400 or 100500) and Yang. Failing costs one level. The attributes keep their kind and the time starts again. |

Bag slots are numbered from 1000 and set slots from 2000, so drops and trades use the same calls as
inventory slots (`UMT2InventoryComponent::FindItem`). Saves use container 2 for the bag and 3 for the
sets. Stones saved in the inventory by earlier versions move to the bag when they are loaded.

The windows are `UMT2DragonSoulWidget`, opened from the equipment panel, and
`UMT2DragonSoulRefineWidget`, opened by NPC 20001. Their Blueprints are `MT2DragonSoul` and
`MT2DragonSoulRefine` (see "Item windows"). The first set shows the character for sky but is called
"Earth", and the second the reverse: the original English client does the same.

Not ported: the original blocks attaching stones for 1.5 seconds after an attack or a skill. Normal
equipment has no such delay in this project either.

To refresh the eight tools: `-run=MT2ConfigureItemBehaviors -DragonSoulToolsOnly`. To refresh the quests:
`-run=MT2ImportQuests -Quests=dragon_soul+dragon_soul_refine`.

## Queued recovery potions and shared recovery data

`UMT2ItemRecoveryTemplate` owns the flat HP/MP quantities shared by queued, instant and
continuing potions. Unrelated use-item classes do not expose recovery fields. All 50 imported
recovery-family assets use the appropriate dedicated subclass and retain their authored defaults.

`UMT2ItemUsePotionTemplate` owns queued-potion policy. A requested resource is eligible only
when its current value plus pending recovery is below maximum. Once eligible, the potion adds
its full integer-scaled quantity, even if the pool then exceeds the current deficit. Repeated
drinks merge into one effect per resource. The multiplier is `100 + Potion Effect Bonus`, capped
by `QueuedPotionMaximumEffectPercent` in Project Settings (default 200%). The class does not
heal instantly or add timers; the existing status-effect processor drains the shared pool at
the configured rates once per second and removes it when spent, full or cleared on death. Each
pass uses legacy integer arithmetic: `min(pool, floor(maximum resource) * rate / 100)`. The
Project Settings defaults are 7% HP and 7% MP; set HP to 9% for YMIR rules. If integer division
produces a zero-point chunk, that pass does not heal or reduce the pool. Config-loaded rates are
bounded to the Project Settings range of 1–100% at runtime.

Combined HP/MP potions preflight both resources, then publish MP followed by HP. If either gate
rejects, neither pool changes and no item is consumed. This deliberately avoids legacy's partial
MP update when a later HP gate rejects. Empty/invalid quantities and dead characters reject.
Inventory retains quest interception, authority/trade validation and one-item consumption.

`-run=MT2ConfigureItemBehaviors -RecoveryPotionsOnly` refreshes this family while preserving
existing ground-mesh references. Other source-authored definitions are reimported; preserve
intentional overrides before running it. Its filter is exclusive with instant/beginner-only modes.
contextual arena/dungeon/war hooks remain tracked under OWN-02S. The shared one-second cadence
and integer drain rounding are implemented under OWN-02D.

## Timed ability, affect and cleanse items

`UMT2ItemUseAbilityUpTemplate` owns its bonus selector, amount, duration and use policy.
Ordinary ability potions support movement speed, attack speed, STR, DEX, VIT, INT, casting
speed, attack grade and defense grade. Reuse refreshes the matching effect, and death removes it.
Speed effects carry the corresponding legacy potion flag. The effect component owns timers
and replication; Inventory consumes exactly one item after an accepted use.
When item-origin effects are restored, their owning template normalizes recognized identity
and death-policy metadata while preserving saved magnitude and remaining duration.

`UMT2ItemUseDewTemplate` specializes ability potions with the legacy Europe-free affect
identity. It also supports magic resistance, rejects an already-active identity/bonus pair,
allows different bonuses to coexist, and preserves its effects through death.

`UMT2ItemUseAffectTemplate` owns its authored affect identity, bonus and duration. A duplicate
identity/bonus pair rejects without consumption. Other bonuses can coexist under the same
identity. Death removes ordinary affects and preserves block-chat and 500-series identities,
matching the legacy rule. PC-bang restricted affects reject pending the eligibility service.

`UMT2ItemUseClearTemplate` asks the shared effect component to remove poison, fire, stun,
slow and configured skill debuffs. Helpful affects remain. It consumes once even when no
bad effect is active, as in the original server.

The importer creates these dedicated parents and decodes dew variants at import time.
`-run=MT2ConfigureItemBehaviors -TimedConsumablesOnly` upgrades existing imported parents
without reimporting proto defaults. It backs up original packages and checks every existing
serialized property before saving. `BackupRoot=` selects a backup directory. Dedicated fields
have versioned load migration; hidden generic fields retain defaults needed by older child
Blueprint delta archives. Gameplay and tooltips use the dedicated fields.

Contextual dungeon/war potion accounting and PC-bang eligibility remain tracked system work.

## Automatic recovery reservoirs

`UMT2ItemAutoRecoveryTemplate` owns activation eligibility and the resource-transfer policy.
Inventory owns each reservoir's remaining capacity, stack splitting, switching and timer.
Using an item toggles it without consuming it; depletion removes the activated single item.
A stack requires enough inventory space to split one item, and rejected activation preserves it.

The reservoir supplies `max resource - current resource - queued recovery`, bounded by its
remaining capacity. It adds this amount to the ordinary queued recovery pool and never heals
instantly or applies Potion Effect Bonus. The shared affect processor drains the pool at its
configured HP/MP rates. Toggling off does not cancel recovery already queued.

Processing pauses while dead or stunned. Activation rejects during trade; existing active items
remain locked against trade, while recovery can continue during an unrelated trade as in legacy.
`AutoRecoveryProcessIntervalSeconds` in Project Settings controls reservoir checks (default one
second, minimum 0.1 seconds). The ordinary pool's one-second drain is unchanged.

Restore preserves capacity, rejects malformed active state and keeps one active reservoir per
resource. Active scheduling resumes without granting capacity. Saved display markers are discarded
and rebuilt from authoritative inventory state. Generation is the only path that initializes a
new reservoir. Switching updates its source item and icon; depletion/removal clears the marker.

The importer recognizes the 14 reservoir IDs in the legacy server's `USE_SPECIAL` handler,
including reward-box and Brazil aliases. Other `USE_SPECIAL` records follow their own template
routing. The existing reward-box reservoirs 76004 and 76005 use MP. The editor commandlet
`-run=MT2ConfigureItemBehaviors -AutoRecoveryResourcesOnly` updates the resource on existing
reservoir Blueprints and backs up the affected packages. Add `-Preview` to list changes.
The 12 installed reservoirs are the only Blueprints on this class. Another 95 `USE_SPECIAL` items
imported before that routing existed were moved off it in Batch 15 with
`-run=MT2ConfigureItemBehaviors -MisclassifiedReservoirsOnly` (supports `-Preview`, keeps ground
meshes). They now use the dedicated classes below or `UMT2ItemUseSpecialTemplate`, which has no native action: use works only when a
quest handles it. Items 39037-39042 share the elixir names but have no legacy server handler, so
they are not reservoirs.

Zen Bean 70102 uses `UMT2KarmaRecoveryItemTemplate`. The importer sets `KarmaRestored` from legacy
VALUE0 (5000 raw alignment = 500 displayed points). Recovery stops at zero, and the item is rejected
without consumption when karma is not negative.

Characters saved before this change can hold the 30 affected items that had a positive capacity with
that capacity in `socket_2`. The value has no effect on native use, but such an item does not stack
with a new one.
Special X reservoir bonuses, arena restrictions and recovery visuals remain tracked under OWN-04B.

## Worn unique items and item lifetimes

Lifetimes are ordinary entries in `Limits`, so any item family can use them:

| Limit | Clock |
| --- | --- |
| `RealTime` | Starts when the item enters a bag. 0 means seven days. |
| `RealTimeFromFirstUse` | Starts when the item is put on. 0 means seven days. |
| `TimerWhileEquipped` | Runs only while the item is worn and its owner is online. |

The importer turns the legacy unique-item values into these limits: VALUE0 is minutes of wear when
VALUE2 is 0, and seconds of real time otherwise. `UMT2InventoryComponent` settles wear time together
with accessory wear and removes the item when it ends. `RemainingWearSeconds` holds the value of the
last settlement; read a worn item through `GetEffectiveWearSeconds`. Saves keep the legacy layout:
`socket_2` counts the minutes left and `socket_1` the seconds left of the current minute. Items saved
before lifetimes existed get a full lifetime the first time they are loaded. A consumed hairstyle
passes its lifetime to the character's hair (`SetHairExpiry`). Tooltips show the time left.
Ride seals wear out in the same way. Dragon Souls keep their own time; see "Dragon Souls".

`UMT2ItemUniqueTemplate` owns the effects of worn unique items. The importer fills them in from the
special item group or the single item:

| Items | Effect while worn |
| --- | --- |
| 70004; 70005, 72001-72003, 72049, 72050 | 20%; 50% more experience |
| 70043, 71016, 72004-72006 | Doubles the chance of every monster drop |
| 71017, 72022-72024 | Doubles Yang from monsters, except King rank |
| 70003, 71012, 72043-72045, 76011 | 30% more experience for the party while the leader wears it |
| 72013-72015 | Better catch table; the fish is named when it bites |
| 70048 | Hides the karma title |
| 70049 | Dropped in place of other equipment on a PvP death |
| 70050; 70051 | Doubles the recovery of negative karma over time; from monsters |
| 71011, 71033, 72028-72030 | Allows emotions; see "Emotions" |
| 70006, 70047, 71005-71007 | Understands, and is understood by, every kingdom; see "Language Rings" |
| 72019-72021 | The storeroom opens with three pages; see "Storeroom" |
| 71135, 71136, 71143, 71145, 71148, 71149, 71158 | Bonuses of their ATTR group, and an effect when put on |

71016 and 71017 are not unique items in the installed item data, so their Blueprints do not have these effects.
Two items of the same group cannot be worn together. In the original, the gold items double the
*chance* that Yang drops; Unreal always pays Yang, so they double the amount. King monsters always
drop it there and are excluded here.

Two rules came with these items. Karma now rises by playing outside safe zones and by killing monsters at most
ten levels below the player (`MobKillKarma*` and `PlayTimeKarma*` in the gameplay settings, in tenths
of a point). Maximum HP/SP percentages, limited to 3500 HP and 800 SP, and flat maximum SP now
work from every source.

These items still have no effect because the system they change does not exist here: 70012 (experience lost on death), 70040 (stamina use) and 70052 (negative privileges). 72016-72018 (third hand) collect Yang automatically, which Unreal does for everyone.
The original gives no effect to 39002, 70046, 70053, 70054, 71008-71010, 72302 and 72303.

## Item windows

The layout, pictures, captions and tooltips of these windows belong to Widget Blueprints in `/Game/UI` and can be changed
in the designer. The C++ class only binds the widgets by name and fills them.

| Blueprint | Used for |
| --- | --- |
| `MT2Storage`, `MT2StoragePassword`, `MT2StorageChangePassword` | Storeroom |
| `MT2Costume` | Costumes, opened from the inventory. `Slot00` and `Slot01` hold the outfit, `Slot02` the hairstyle. |
| `MT2PrivateShop`, `MT2PrivateShopSign` | Private shop and the board above it |
| `MT2DragonSoul`, `MT2DragonSoulRefine` | Dragon Souls. Names of the types, tints and the picture of a locked slot are class defaults. |
| `MT2EmotionPage`, `MT2EmotionSlot` | Emotions, placed in `MT2CharacterWindow` |
| `MT2Question` | The question inside every window: yes/no, a single OK, or a line of text |
| `MT2Shop` | Shop of an NPC |
| `MT2RefinementDialog`, `MT2RefinementMaterial`, `MT2ItemCell` | Refinement, one material of it, and an item on as many slots as it takes |
| `MT2ItemTooltip`, `MT2TooltipSocket` | Tooltip of every item, one socket of it. Colours and the gap between groups are class defaults. |
| `MT2SkillTooltip` | Tooltip of a skill, with the same settings |
| `MT2QuestDialog`, `MT2QuestDialogOption` | Conversation of a quest and one of its answers. `DialogSizeBox` holds the smallest size. |
| `MT2QuestLog`, `MT2QuestLogEntry` | Quest page, placed in `MT2CharacterWindow`, and one quest |
| `MT2SkillPage`, `MT2SkillSlot` | Skill page, placed in `MT2CharacterWindow`, and its slots. `MT2QuickSlot` contains one with `Display Only`. |

The storeroom, private shop, Dragon Soul and NPC shop windows derive from `UMT2WindowWidget` and need `WindowPanel`, `TitleBarWidget` and `QuestionWidget`. Their item slots are
`MT2InventorySlot` widgets called `Slot00`, `Slot01` and so on; they can stand anywhere, and the Blueprint does not
compile when one is missing. The title is a property of the title bar, and `Show Background` hides the frame of a slot
whose window picture already has one. The window is dragged by its title bar, and a chosen button keeps its own
pressed picture. The skill page finds its slots the same way: `ActiveSlot00` to `ActiveSlot23`, three grades per skill, and
`SupportSlot00` to `SupportSlot11`. The classes are loaded through the `UI_MT2...` keys in `Config/DefaultGame.ini`.

`LineText` in a tooltip is an example: every line copies its font, wrapping, alignment and margins, and takes its colour from the
class defaults. Rows that repeat (materials, answers, quests, sockets) are Blueprints of their own, chosen in the class
defaults of the Blueprint that lists them.

`-run=MT2GenerateUIBlueprints -ItemWindows` creates the Blueprints that are missing and never changes existing ones. To
get the original layout of one back, delete it first.

## Storeroom

The storekeeper (quest `stash`) rents a storeroom for 500 Yang. It belongs to the account, so all its
characters share it. The storeroom button of the inventory opens it anywhere, without renting it first. The rules are in `UMT2StorageComponent` on the player; the windows are in `UI/MT2StorageWidget`,
with the Blueprints `MT2Storage`, `MT2StoragePassword` and `MT2StorageChangePassword` (see "Item windows").

| Rule | Behavior |
| --- | --- |
| Size | One page of 5 x 9 cells. Three pages when it is opened while wearing a Storage Chest (72019, 72020, 72021). Without the chest the other pages are hidden; their items are kept. Items cannot cross a page edge. |
| Password | At most six characters, `000000` until it is changed in the window. Stored as a salted hash. |
| Opening | Only within 1000 units of the place where the password was asked for (at the storekeeper, or with the storeroom button of the inventory), once every ten seconds (a wrong password counts too), and not while trading, selling or visiting a private shop. |
| Moving items | Whole stacks into free cells. Stacks merge only inside the storeroom. Dragon Souls go back to their own bag. Refused: items with the anti-storage flag, 71009, active recovery potions. |
| While open | No trade, private shop or NPC shop. Teleport scrolls and the Wedding Ring are refused, and for ten seconds after opening. |
| Closing | By hand, by death, or by walking more than 1000 units away. Closing saves the character. |

The storeroom is read from the database the first time a character opens it and then saved in the same transaction as
the character (`account_storage`, `account_items`), so an item is never in both places or in neither. Without
persistence it lasts as long as the character.

Not ported: the item shop storeroom (`game.open_mall`), because nothing delivers items to it, and storing an item
straight from an equipment slot. The importer accepts `game.set_safebox_level(1)`; other sizes stay unconverted.

To refresh the chests: `-run=MT2ConfigureItemBehaviors -UniqueItemsOnly -Vnums=72019_72020_72021`. To refresh the quest:
`-run=MT2ImportQuests -Quests=warehouse -Verify=BP_Quest_stash`.

## Inventory buttons

| Button | Behavior |
| --- | --- |
| Costumes | Opens and closes the costume window. It disappears and comes back together with the inventory. |
| Storeroom (dragon) | Asks for the storeroom password; closes the storeroom when it is open. The original opens the item shop storeroom here, which is not ported. |
| Dragon Stone Alchemy | Opens the Dragon Soul window |
| I and II | Second equipment page. The original hides both, and so does `MT2EquipmentPanel`; they have no function. |

### Outfits

A worn outfit replaces the body of the character and hides the armour below it, which keeps giving its bonuses. Taking it off brings back the armour, or the starting clothes. Other players and the character selection show it too. While it is worn the glow of a +7 or better armour is hidden. In the old client that glow stayed until the character was loaded again.

Each outfit Blueprint lists its models under `Costume | Body`, one for each race and sex, with the materials that give it its colour. They come from the shape tables (`<race>_m.msm`, `<race>_w.msm`), with the shape in Value3 of the item, as for armour. After changing those tables or the imported meshes, run:

```powershell
& 'F:/Engine2/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' F:/UnrealLongju/UnrealLongju.uproject -run=MT2ImportItems -OutfitBodiesOnly -nullrhi -unattended
```

It rewrites only that list in the 307 outfits and the colour materials in `Materials/ArmorOverrides`. It uses meshes that are already imported.

## Private shop

A Bundle (50200) or a Silk Bundle (71049) opens a shop where the player stands. The rules are in
`UMT2PrivateShopComponent` on the player, the window is `UMT2PrivateShopWidget`, and the sign over the
stall is `UMT2PrivateShopSignComponent`.

| Rule | Behavior |
| --- | --- |
| Opening | Using the item asks for a name (32 characters), then shows 5 x 8 cells to fill from the inventory, with a price for each stack. Not possible while trading, talking, stunned, dead, or wearing body armour or a body costume. |
| Cost | One Bundle, taken when the shop opens. A Silk Bundle in the bag is used first: it is not consumed, lasts ten days and remembers the last price per piece of 40 items (`player_private_shop_prices`). |
| Not for sale | Items marked against trade or against private shops, and active recovery potions. |
| While open | A stall replaces the character. The keeper cannot move, attack, cast, ride, trade or use, move, wear or drop items. Items on sale do not count for quests and recipes, and new ones do not stack onto them. |
| Buying | Clicking the stall walks to it and opens the shop. A sale moves the whole stack and the Yang together, within 20 m. The window closes by itself at 10 m. Sold cells stay empty. |
| Closing | By the keeper, on stun, death or logout. A keeper who dies loses no items. |

`PrivateShopTaxPercent` in the gameplay settings takes a share of each sale, 0 by default, like the
original event flag `personal_shop`. The legs of the stall reach into the ground in the original model too.

Differences from the original: there is no limit on the total Yang, because Unreal has none, and names
are not checked for banned words. 72007-72009, also called Silk Bundle, do nothing in the original
because its server only looks for 71049.

`-run=MT2ConfigureItemBehaviors -DirectUseItemsOnly -Vnums=50200_71049` refreshes both items.

## Invisibility

Grilled Loach (27877) and the vanishing hand mirror (72305) make the player invisible for 300 seconds.
Both proto rows carry another duration value (72305 says 180) that the original server ignores. Using
another item restarts the timer. The class is `UMT2ItemUseInvisibilityTemplate`.

| While invisible | Behavior |
| --- | --- |
| Drawing | Nobody sees the character, not even its own player, as in the original client. The server hides the whole actor, so mount, effects, name, shop stall and minimap marker disappear too. |
| Selection | Other players cannot select it, clicks go through it, and an existing selection is dropped. Area attacks still hit. |
| Monsters | Aggressive monsters and the summons of a Metin stone do not notice it. A monster it hits, or one already fighting it, goes on. |
| Ends | After 300 seconds or on death. Attacking and casting do not end it. It is saved with the character. |

The effect bar shows "Invisible"; the original client had no icon for it. 72305 has no icon, no
description and the English name "NoNAme" in the original data as well.

`-run=MT2ConfigureItemBehaviors -DirectUseItemsOnly -Vnums=27877_72305` refreshes both items.

## Marriage

Two players marry through the original quest `marriage_manage`, and ten items work for couples.
`UMT2MarriageSubsystem` holds the rules, `UMT2MarriageComponent` on the PlayerState shows them to the owner.

| Step | Behavior |
| --- | --- |
| Proposal | At the Old Lady (9006). Both need level 25, at most 15 levels apart, opposite sex, same empire, an Engagement Ring (70301) and wedding clothes (11901-11904). The proposer pays 1,000,000 Yang. The partner stands nearby and has 30 seconds to say yes. Both rings become Wedding Rings (70302). |
| Party | Both go to the wedding map (81) for up to 60 minutes. Others can join through the Old Lady. At the planner (9011) the couple can marry, switch the music, make it night, and end the party. |
| End of the party | Everyone returns to where they came from after 5 seconds. Guests from level 10 get five 27002. Without a ceremony the engagement ends too. |
| Divorce | At the guards (11000, 11002, 11004), from one day after the engagement: 500,000 Yang each if both agree, 1,000,000 for one alone. |

**Love points** start at 50% and grow with the days since the engagement (1% each, 30 at most) and with
the experience gained while both are on the same map (1% per million points, 30 at most). A married
player sees the spouse in the "Family" group of the messenger, and a heart in the effect bar while the
spouse is on the same map. Both tooltips show the percentage.

| Items | Effect |
| --- | --- |
| 70302 Wedding Ring | Takes the player to the partner, on any map of the same channel, for 30% of the maximum SP. Never used up. Refused towards dungeons, castles, arenas and weddings, and below the level the map needs. |
| 71069, 71071 | +4/5/6/8% piercing or critical hits. |
| 71070 | +10/12/15/20% experience. |
| 71072 | 4/5/6/8% less damage taken. |
| 71073, 71074 | +20/25/30/40 attack, +12/16/20/30 defence. |
| 72010, 72011, 72012 Lovebird Feathers | 2% a day and three times the points from experience, both up to 40%. |

The four values are for love below 65%, 80%, 100% and for 100%. Only married players can wear the six
jewels. One jewel, worn by either spouse, works for both while they are on the same map; a second equal
one adds nothing. Fighting bonuses count only between players and monsters. The original names
percentages of up to 15 in the text of 71072; its server uses 8.

The coordinator decides and stores marriages in the `marriages` table; map servers send requests to it.
Without a coordinator (PIE, offline) the same code runs in the game process. Parties are kept in memory:
a restart ends them, and with them the engagements without a ceremony. Values are in the "Marriage"
category of the gameplay settings.

Missing compared with the original:

- Every couple has its own copy of the wedding map there. Here all share one; music and night are separate.
- Snow: the option answers that it is not available.
- Guests below level 10 are not turned into observers.
- 72010-72012 have no icon in the supplied client either.

As in the original, the price and rings are exchanged before the last page of the proposal. Closing that
page with X skips the engagement.

```
-run=MT2ConfigureItemBehaviors -DirectUseItemsOnly -Vnums=70302
-run=MT2ConfigureItemBehaviors -UniqueItemsOnly -Vnums=71069_71070_71071_71072_71073_71074_72010_72011_72012
-run=MT2ImportQuests -Quests=marriage_manage -Verify=BP_Quest_marriage_manage
```

## Emotions

Emotion Masks (71011, 71033, 72028-72030) let the wearer use the emotions; on the wedding map everybody
can. `UMT2EmotionComponent` on the player holds the rules, `MT2Emotions` the list, and
`UMT2EmotionPageWidget` is the page in the character window. The Blueprint `MT2EmotionPage` decides which
emotion each `MT2EmotionSlot` shows and where it stands.

| Rule | Behavior |
| --- | --- |
| Starting one | Right click on the page, a quick slot (drag the icon there), or its chat command, such as `/clap` or `/dance1`. |
| Emotions | 12 gestures, 6 dances, and 3 with a partner: kiss, French kiss and slap. The partner is the current target. |
| Partner | 10 cm to 5 m away. Kisses need the opposite sex. The partner must have agreed with **Emotions** in the target window, or be the spouse. An accepted emotion also gives consent the other way. |
| While performing | The one who starts is placed one metre from the partner, face to face. A kiss holds both until it ends; walking ends the others. |
| Refused | While riding, dead, stunned, transformed, fishing, mining or held by another emotion. |

The original server only knows 71011 and 71033. The other three have the same description and group, so
they work here too. 71033 has no icon in the supplied client either.

Differences from the original: half a second must pass between two emotions; the original instead waited
half a second before those with a partner. Sounds start at a typical time, not at the time in each motion file,
and a slap has no cry of pain.

## Language Rings

Players of another kingdom read only part of what is said on the map. The rest of the letters is replaced
(`MT2ForeignSpeech`), separately for every listener.

| Who | Understands |
| --- | --- |
| Same kingdom | Everything |
| Another kingdom | 10% of the letters, plus twice the power of skills 126-128: 20% at level 1, 54% at 10, everything at 20 |
| Wearer of 70006, 70047 or 71005-71007, and game masters | Everything; everybody also understands them |

World chat with `!`, party, guild and private messages are never scrambled. `bScrambleForeignSpeech` in the gameplay
settings turns the rule off; the percentages are there too.

Differences from the original: its three letter tables (`lang1.cvt` to `lang3.cvt`) are missing from the
supplied files, so each kingdom has a new alphabet. Private messages were scrambled there; here they
stay readable, because stored messages do not record the sender's kingdom.

```
-run=MT2ConfigureItemBehaviors -UniqueItemsOnly -Vnums=70006_70047_71005_71006_71007_71011_71033_72028_72029_72030
```

## Direct-use special items

These `USE_SPECIAL` items have native classes in `Source/Metin2/Items/Use`:

| Items | Class | Behavior |
| --- | --- | --- |
| 50020, 50021, 50022 | `UMT2ResourceRefillItemTemplate` | Fills HP, MP or stamina. Consumed even when already full, as in the original. |
| 71107 | `UMT2KarmaIncreaseItemTemplate` | Adds 2000 karma up to the maximum, once every 8 hours. The last use is kept in the legacy quest flag. |
| 27987 | `UMT2RandomRewardItemTemplate` | 50% stone piece, 45% nothing, 2% white, 2% blue, 1% blood pearl. |
| 27996 | `UMT2RandomRewardItemTemplate` | Consumed without any effect; the original effect is commented out. |
| 71092 | `UMT2PolymorphRemovalItemTemplate` | Ends the polymorph of the selected character, or of the user with no selection. Never consumed. |
| 50011, 50023, 50024, 50025, 50031, 50032 | `UMT2RewardGroupItemTemplate` | Rolls the item's loot table. 50024 and 50032 are for women, 50025 and 50031 for men; the wrong sex keeps the item. |
| 70201-70206 | `UMT2HairDyeItemTemplate` | Bleach restores the natural colour. A dye needs three levels since the last one, kept in the legacy quest flag. Refused with a hairstyle (shape 1001 or higher) or a worn hair costume. |
| 50183, 50216 | `UMT2FestivalBonusItemTemplate` | 30 minutes of +10 movement speed, +5% damage and +10% experience, lost on death. A second 50183 restarts the timer; a second 50216 is refused. |
| 50100-50106, 71013 | `UMT2FireworkItemTemplate` | A rocket that everyone nearby sees. 71013 picks one of six bursts. |
| 50107, 50108 | `UMT2TimedEffectItemTemplate` | 5 minutes of +30% stun chance, lost on death. |
| 27610 | `UMT2TimedEffectItemTemplate` | For 20 minutes the chat names the fish as soon as it bites. |
| 27989, 76006 | `UMT2MetinDetectorItemTemplate` | Points at the nearest Metin stone of the map, for the user only. Breaks at the sixth use. |
| 50004 | `UMT2TreasureDetectorItemTemplate` | The first use hides a treasure on the map, the next ones point to it. Reaching it within 10 m gives a reward that depends on the uses; the tenth use without it gives 27002. |
| 70014 | `UMT2StatResetItemTemplate` | Allows one spent stat point to be taken back. |
| 50026 | `UMT2StoredYangItemTemplate` | Pays the Yang saved on the item. Nothing in the original creates it with a value. |
| 70008 | `UMT2WhiteFlagItemTemplate` | Monsters forget the player and ignore them for 5 seconds, or until they attack or cast a skill. |

The damage bonus is added to the finished hit, 300 points at most, for basic attacks and skills.

**Stun.** A basic attack rolls the attacker's `StunChance`, from items or from 50107 and 50108. The
victim cannot walk, attack or cast for 2 seconds, or 4 if it is a monster hit by a player. `ImmuneStun`,
the stun immunity of a worn item and the mob's own immunity stop nine stuns in ten.

**Stat resets.** The character window shows a minus button beside each stat while resets are left. A stat
never goes below the starting value of the race, and the buttons do nothing while transformed. The count
is saved in the `player_stat_resets` table.

**Detectors.** Uses and treasure position are saved on the item. As in the original, the Metin detector
draws the medium arrow for the closest stones (under 100 m) and the small one up to 700 m. With a full bag
the treasure detector is kept. Reward 50001 comes without the lottery number the original stored in its
database.

A loot table row can release mobs as well as give items, Yang or experience. They appear within 5 m of
the opener and attack. `-run=MT2ConfigureItemBehaviors -MobCratesOnly` refreshes the gift and treasure
boxes that contain such rows. Slow, HP drain and poison outcomes are not supported; the Italian table
has none.

Amounts come from the item proto; the clam odds are hardcoded in the original and use its table for
localized servers. With a full bag the clam stays closed, while the original drops the reward on the
ground. `-run=MT2ConfigureItemBehaviors -DirectUseItemsOnly` refreshes these Blueprints and the
training books below; `-Vnums=50060_50061` limits it to the listed items.

### Training books

`UMT2SkillTrainingBookItemTemplate` raises support skills from level 0:

| Items | Skill | Chance | Limits |
| --- | --- | --- | --- |
| 50301, 50302, 50303 | Leadership | Mastery-book chance (35%) | Skill level 0-19, 20-29, 30-39 |
| 50304, 50305, 50306 | Combo | 20%, 70%, 100% | Character level 30, then 50; two levels |
| 50311, 50312, 50313 | Shinsoo, Chunjo, Jinno language | 50% | Not the reader's own empire; 20 levels |
| 50314, 50315, 50316 | Polymorph | 80%, 40%, 20% | Skill level 0-19, 20-29, 30-39; character level 15, 25, 35 |
| 50061 | Horse summoning | 50% | 10 levels |
| 50600 | Mining | 50% | 40 levels |
| 50902, 50903, 50904 | None | - | Refused and kept: the original skill does not exist |

A read consumes the book whether it succeeds or not. Experience, waiting time and the two one-shot
reading items follow the project's [skill-book settings](OldGameResearch/SkillBooks.md). Leadership
spends the experience and, from skill level 21, needs several successful reads per level. The other
books only require the experience to be there. The book bonus adds half of the book's own chance.

`UMT2HorseTrainingBookItemTemplate` (50060) gives one horse skill point with a 50% chance from
character level 50. Only a success starts the waiting time. It is refused at 20 unspent points or
60 trained horse skill levels. The points are spent on the riding page of the
skill window; see [horse skills](OldGameResearch/SkillSystem.md#horse-skills-in-unreal).

Unlike the original, a character without a skill group is refused instead of losing the book.

The remaining `USE_SPECIAL` items and what each needs are listed under C-096 in the implementation
tracker.

## Continuous recovery potions

`UMT2ItemUsePotionContinueTemplate` owns fixed-per-second recovery. It chooses HP when
`HealthRecovery` is positive, otherwise MP, and uses `RecoveryDurationSeconds` from legacy
VALUE2. Potion Effect Bonus does not scale this variant. Using another potion for the same
resource replaces its rate and refreshes its duration; HP and MP effects can coexist.

Full resources still allow use and consume one item. Recovery caps at maximum without ending
early, so later damage or MP use can benefit during the remaining duration. The existing
status-effect system ticks and expires the effect; death removes it. Invalid quantities,
nonpositive duration, missing/uninitialized resources, dead characters and mismatched inventory
owners reject. Inventory retains quest interception, authority checks and consumption.

The dedicated recovery duration is editable on the item. Versioned loading transfers legacy
buff-duration defaults into this field, including inherited, zero and negative child overrides.
The legacy value remains hidden compatibility data so child defaults can deserialize correctly;
gameplay and the tooltip read only the dedicated field. Reimport updates the hidden compatibility
default too, so older children can still load. Unrelated buff fields are hidden on this class.
The currently imported 50 recovery assets contain queued and instant variants; continuous
potions require a corresponding source definition or an authored Blueprint of this class.

## Instant recovery potions

`UMT2ItemUsePotionNoDelayTemplate` owns instant recovery and the HP/MP percentage fields.
All 28 imported instant potions use this dedicated parent. Inventory retains quest interception,
authority/trade/death validation and source consumption; the class returns Consume only when
an applicable resource is below maximum. Full resources or no applicable recovery reject
without consuming an item. Queued and continuing potions retain separate recovery policies.

The legacy operation order is flat HP, flat MP, percent HP, percent MP. Flat amounts scale by
Potion Effect Bonus without the queued-potion cap; percentages do not receive that bonus.
Each amount truncates to an integer before application and caps at maximum resource. Recovery
values remain editable on item assets. Existing tooltip lines read the dedicated class fields.

To refresh only this family from configured legacy data, run the editor commandlet
`-run=MT2ConfigureItemBehaviors -InstantPotionsOnly`; this reimports definitions, so preserve
intentional authored overrides before running it. It cannot be combined with the beginner
bonus-only filter. Arena quotas, seed/moon-bottle timing and dungeon/war potion reporting
remain explicit dependencies under OWN-02S; core recovery does not imply those systems exist.

## Instance sockets and equipment amplification

Common instance data contains count, expiry, presentation state and one typed family payload.
Equipment bonuses, Metin sockets, accessory sockets, rod proficiency/bait, pickaxe proficiency,
fish length, skill definitions, blend parameters and recovery reservoirs have separate named state
structs under `Items/State`. Initial family state is authored on the corresponding template, not
on the shared base. Item/skill references use class/object pickers. Refinement chains and fish
reward links use soft class references to avoid circular Blueprint loads.

Save JSON retains `socket_0` through `socket_2` for legacy compatibility. Native codecs translate
those columns and Lua `item.get_socket/set_socket` into the appropriate named state. Arbitrary
quest scratch values and unresolved legacy records stay in non-Blueprint compatibility structs;
they are not designer-facing reference selectors. Binary archives carry a custom version, with
readers for the previous flat record and its Blueprint default text. Missing definitions must not
cause opaque records to be discarded. Stack identity includes socket values; transferring or
restoring an item must not reroll an existing blend.
Restoring a valid blend with all three sockets zero initializes its first roll; restoring nonzero
socket data never rerolls it.
If a template or registry is unavailable, normalization preserves the existing socket representation
instead of inferring that the item is numeric and discarding its equipment data.

## Skill-forget items

Skill-forget items retain the old selected skill in legacy socket 0, represented at runtime by a
typed skill-definition reference. Newly generated standard items choose from the configured
standard vnum range; the anti-skill item uses its separate configured range. The selected skill is
stored on the item once and is never rerolled when loading an existing item. Both item vnums and
skill ranges are editable in Project Settings → Gameplay → Skills → Skill Forget Items.

Using the item is server-authoritative and follows the legacy `CHARACTER::SkillLevelDown` gates:
the character must have selected a skill group, the skill definition must exist and be learnable
for the character, the skill must have a nonzero level below normal mastery, and polymorph blocks
the action. Anti-skill alternatives remain mutually exclusive within their legacy families. A
successful use reduces exactly one level and awards one point to the matching combat, sub-skill or
horse-skill pool. A failed downgrade leaves the item intact; a malformed unassigned item is
destroyed and reports failure, as in `CHARACTER::UseItemEx`.

Combat points use the existing player field. Sub-skill and horse-skill points are owner-replicated
and saved in a separate `player_skill_points` table so existing databases migrate without altering
the original `players` table. Old saves without this row load both pools as zero.

Energy sums normal/rare runtime item attributes by APPLY across the eligible worn slots, then
truncates `sum * percent / 100` once per APPLY. It does not amplify prototype applies, weapon base
damage or socket stones. Equipment changes and affect changes rebuild the bonuses. Eligible slots
are editable under Gameplay → Items → Attribute Amplification.

## Fish and campfires

The item importer reads `fishing.txt`, preserving its ASCII column separators despite CP949 names,
and ignores its spreadsheet totals footer. Localized display names still come from the item proto.
Opening a live fish rolls over 10,000 outcomes: 6,000 dead-fish outcomes, 2,000 fishbone outcomes,
and the remaining 2,000 distributed among the ten source use results. Empty/water-stone/treasure-map
results intentionally award nothing, as in the reference server. Dead fish cannot be opened.

Campfire item 27600 spawns the stationary NPC 12000 in front of the player on valid, dry ground.
The authoritative actor expires after 40 seconds by default. Placement distance, lifetime, trace
extents, collision and imported log mesh/fire effect are editable in Project Settings → Metin2
Fishing → Campfire. Visual assets load only on rendering instances, not on dedicated servers.
Giving a supported live/dead fish stack to a nearby campfire exchanges the whole stack for its
table-defined roasted item. Cooked fish use their normal consumable subtype.

Conversions plan output placement before committing inventory changes. Missing definitions,
insufficient space, death, remote interaction and trading reject the action without taking fish.
This deliberately avoids losing the input or partially delivering rewards when inventory is full.

`MT2ConfigureItemBehaviors` refreshes only blend, fish, campfire and affected consumable Blueprints;
`-Preview` validates/displays the selection without saving assets. It uses configured legacy source
paths; packaged runtime never reads those external tables.

`MT2ItemAuthoringMigration` snapshots item assets and their complete defaults under
`Saved/ItemAuthoringMigration`. Its `-Apply` phase validates family defaults against that snapshot,
resolves typed references after all item classes exist, compiles the Blueprints and saves them.
It retains the original backups. Normal imports refresh source-owned links and can resolve targets
from the existing registry during a partial import.

## Sources and verification

Primary server sources: `game/src/char_item.cpp`, `char_skill.cpp`, `item.cpp`, `char_affect.cpp`, `blend_item.cpp`,
`polymorph.cpp`, `dragon_soul.cpp`, `char_dragonsoul.cpp`, `fishing.cpp` and `common/enums.h`.
Tables: `share/locale/italy/blend.txt`, `dragon_soul_table.txt` and quest scripts.
Primary client sources: `source/UserInterface/InstanceBase*`, `PythonPlayer*`, item protocol handling
and `uitooltip.py`/inventory/Dragon Soul windows in the client scripts.

Reference text proto inspected for the audit contains 5,743 rows. It is research input, not the
runtime registry: imported/cooked item Blueprints and their actual generated data determine what can
be played. The audit must not equate the number of C++ family classes with functional item coverage.
