# Units

Units, heroes, items.

The whole picture is in [ARCHITECTURE.md](../../ARCHITECTURE.md). These are the rules for this module.

**Connected, but the old code still does a part of the work:** the module owns units, heroes, items and vaults, and `_UNITS`, `_HEROES2` and `_ITEMS` are windows onto it (see [Game](../Game/CLAUDE.md)). `FUnitSubsystem` and `FItemSubsystem` do everything in `IUnits` and `IItems`. The heroes of a wizard are a plain class, `FHeroRoster`, without an interface, and what is still old code is compared with it every turn of three worlds. Upkeep, food, fame, moves, hits, levels, how stacks move, training and healing between turns, new units, lost units, hiring heroes, mercenaries and Chaos Channels come from the module. The other old functions in the tables below go one after the other, see [PLAN.md](../../PLAN.md).

**May use:** The rules group. That is Defs, Core, GameApi and the `Public` headers of World, Pathfinding, Units, Towns, Wizards, Spells, Battle, Diplomacy and Session.

## Rules

- A unit has an `FUnitId` that never changes and is never used again. The counter is saved.
- There is no stack object. A stack is the units on one square.
- A dead unit is removed at once and its ID is no longer found. No half-dead units with owner -1.
- Values of a unit after all bonuses are calculated in one place.
- Every wizard is treated the same. Nothing here knows who is a person and who is an AI.
- Inside the module: `FUnitSubsystem` owns one `FHeroRoster` for each wizard and uses `IItems`. Neither of them knows units.
- A hero is in one list of his roster: in service, candidate or dead. In none: lost for good. There is no state besides that.
- `RollHeroes()` belongs to the creation of a game, and `HeroUtils` has the rules that need no data of their own.
- Still to do: name, slot and items of a hero in service are in `FUnit::Hero` (`FHeroGear`). They move to `FHero`. Level and experience stay in `FUnit`, for all units (Łukasz, 2026-12-25).
- What it needs from Spells and Towns, which come later in the order, is passed in: `FOverlandEnchantmentSet`, `FGarrisonedTown`.
- No drawing, no input, no waiting for anything except an answer from `IPlayerDecisions`.
- `Public` has interfaces, plain data and the function that creates the module. Classes are in `Private`.
- Data is private. It is saved and loaded with `Serialize(FArchive &)`, which works both ways.

## Comes from the old code

`UNITTYPE`, `UnitMove`, `Items`, `ItemMake` (rules), `WZD_o059`, `WZD_o108`, `WZD_o146`, `UNITSTK` (rules), `HIRE` (rules), `SETTLE`, parts of `CITYCALC` and `Spells132`.

Not here: the values in a battle and the strength of a unit (Battle), moving stacks and pushing out a unit that has no room (Session, needs towns, lairs and terrain), roads, purifying and melding (World, Towns), which hero carries what for a computer player (AI), windows (GameUI).

## Task

Both tasks are finished. The tables stay here until the module is connected, because they say which old function is replaced by what.

### Task: units

**Replaces**

| New | Old |
|---|---|
| `Create`, `Make` | `NEXTTURN.cpp`: `Create_Unit`, without what it does to the town. **Done** |
| `Remove` | `CITYCALC.cpp`: `Kill_Unit`. **Done**. `NEXTTURN.cpp`: `Delete_Dead_Units` waits for Battle |
| `GetAt`, `CountAt` | `WZD_o059.cpp`: `Player_Army_At_Square`, `Enemy_Army_At_Square`, `Army_At_Square_2`, `Army_At_Square_3`, `Army_At_City`; `CITYCALC.cpp`: `Army_At_Square_1` |
| `GetTotals`, `GetGoldUpkeep`, `GetManaUpkeep` | `CITYCALC.cpp`: `Unit_Gold_Upkeep`, `Player_Armies_Gold_Upkeep`, `Player_Armies_Food_Upkeep`, `Players_Normal_Units`, `Unit_Mana_Upkeep`, and the sum in `Player_Armies_And_Enchantments_Mana_Upkeep`. **Done** |
| `GetFame` | `CITYCALC.cpp`: `Player_Fame`. **Done** |
| `GetMoves` | `NEXTTURN.cpp`: `Unit_Moves2`. **Done** |
| `GetMaxHits` | `COMBINIT.cpp`: `Unit_Hit_Points`. **Done** |
| `UpdateLevel` | `CITYCALC.cpp`: `Calc_Unit_Level`. **Done** |
| `UpdateBaseLevel` | `CITYCALC.cpp`: `Unit_Base_Level`. **Done** |
| `GetStackMoves` | `UnitMove.cpp`: `Army_Movement_Modes`; `MainScr.cpp`: `Army_Moves2`. **Done** |
| `GetBoatRiders`, `FindBoatRiders` | `MainScr.cpp`: `Army_Boatriders`. **Done**. The `Unit_Has_...` functions stay, others use them |
| `FindWeakestOfTooMany`, `FindWeakest` | `CITYCALC.cpp`: `Evict_Weakest_Unit`, the choice only. **Done** |
| `HasFreeHeroSlot`, `Hire`, `Resurrect` | `CITYCALC.cpp`: `Hero_Slot_Open`; `Spells132.cpp`: `Hire_Hero`. **Done** |
| `PickPrisoner`, `AddPrisoner` | `HeroUtils::PickRandom` for the class Hero, free of charge; the rules in `HIRE.cpp`: `Hire_Hero_Popup` |
| `ApplyChaosChannels` | `Spells129.cpp`: `Apply_Chaos_Channels`. **Done** |
| `RollMercenaries` | `CITYCALC.cpp`: `Generate_Mercenaries`, up to the cost before Charismatic. **Done** |
| `RefreshMoves` | `NEXTTURN.cpp`: the loop in `Update_Units_MvsSts`. **Done** |
| `Train` | `NEXTTURN.cpp`: `Do_All_Units_XP_Check`. **Done** |
| `Heal` | `NEXTTURN.cpp`: `Heal_All_Units`, `Heal_Unit`. **Done** |

**Traps**

- The order of the units decides random numbers and choices, so keep the order they were created in; removing one closes the gap.
- `Create`: with `bIsFromTown` Alchemy (only without better weapons), Chaos Surge, then the level, in this order. With experience only the level. Without both there is no level at all, not even with Warlord. `Make` gives the same unit without the limits and without adding it.
- Level: experience is cut at the limit, Heroism is removed when the unit has reached elite by itself, then Warlord, then Crusade. Types from Magic Spirit on keep the level they have. The limit is 8.
- `Remove`: the level that is kept is that of `UpdateBaseLevel()`, without bonuses. The Chosen always loses his items and is never gone, whatever the loss. The old code makes a lost hero free again, not dead (`Level` stays positive), so Resurrection never finds anyone. Keep that, it is on the list of bugs.
- Upkeep: only noble heroes and The Chosen are free. The percentage of `SetUpkeepPercent` is applied to each unit, rounded down, 100 for a person, 75 on Hard and 50 on Impossible for the others. In the old code this includes monsters.
- `GetManaUpkeep` counts enchantments only up to the first missing one (see the bugs in PLAN.md), and `(type & 0x22) == 0` was meant to be The Chosen: many normal units match.
- `GetFame`: the fame of legendary heroes is commented out in the old code, so `HeroFame` is always 0. Keep that, too.
- `GetMoves`: items and spells together, Flight at least 6, then wings of Chaos Channels at least 4, Endurance once, moves of items, and Wind Mastery at the end, of all wizards added up.
- `GetMaxHits`: Lion Heart only from spells, not from items; Heroism only up to level 3.
- `GetStackMoves`: as the original, it counts swimmers and flyers twice in some cases. Do not simplify it: `FStacksTest` has the strange cases, and the old function to compare with is gone.
- `GetAt`: the old functions differ in units in a tower, the limit of 9, and dead units. `Heal`, `Train` and `FindWeakestOfTooMany` only look at the plane the unit is on, as `Army_At_Square_1` does.
- `FindWeakestOfTooMany`: the last of the lowest. The new unit itself can be the one.
- `Heal`: one random number for each damaged unit, in the order of the units. A healer heals the whole square after its own turn, so those created after it do not get the normal healing any more, but one with a strange rate of 66. Undead and units of Death never heal, but a healer among them heals others.
- `Train`: `ResistsStasis` is called for each unit in stasis, in the order of the units, because it uses random numbers. The bridge calls `Load_Battle_Unit` and `Combat_Resistance_Check` with -5. Herb Mastery is there, not in `Heal`. Armsmasters train only normal units, the best one counts, and heroes on the square of an earlier one are skipped, which ends up in the wrong place for normal units (`Hero_Slot` -1).
- `FHeroReachedLevel` is sent for every wizard, at the place where the old code opens its window.
- `RollMercenaries`: the original compares the first cost with memory that was never set, in every attempt. When that is more than half the turn number, no attempt succeeds, but each rolls its type. The caller passes it as `LeftoverCost`. Being too expensive and Charismatic are up to the caller, too.
- The old code uses the item in slot 0 by mistake when a spell has taken a hero's items (0 instead of -1). Such heroes come from the bridge with an item that may not exist any more; leave them out.
- After `ReadUnits()` call `Ids.Reserve()` with the largest ID.

**Tests**

- Unit tests for every method with fakes, and `Serialize` with damaged data.
- On real worlds, 3 seeds, 60 turns, before every turn: the module filled from `ReadUnits()`, `ReadHeroes()` and `ReadItems()` against each old function in the table. Enchantments, mutations, damage, heroes with items, Time Stop and overland enchantments are rare: set them in the old data for some of the turns.

### Task: heroes and items

**Replaces**

| New | Old |
|---|---|
| `RollHeroes` | `INITGAME.cpp`: `Init_Heroes` |
| `HeroUtils::PickRandom` | `NEXTTURN.cpp`: `Pick_Random_Hero` |
| `FHeroRoster::GetDead` | `NEXTTURN.cpp`: `Player_Dead_Hero_Count`; `Spells132.cpp`: the list in `Cast_Resurrection` |
| `GetItemSlots` | `Spells130.cpp`: `Hero_Slot_Types` |
| `FitsSlot` | the table at `e_ITEM_SLOT_TYPES`; `Items.cpp` and `ItemScrn.cpp` where an item is put into a slot |
| `IItems::CreateRandom` | `ItemMake.cpp`: `Make_Item`, `Create_Random_Item`, `Add_Item` |
| `IItems::Calculate` | `ItemMake.cpp`: `Get_Item_Cost`, `Get_Item_Name`, `Create_Item_Record` |
| `IItems::Add`, `Remove` | `ItemMake.cpp`: `Activate_Item`; `Items.cpp`: `Remove_Item` |

**Traps**

- `Roll`: always for 5 wizards, also when fewer play, or the random numbers after it differ. The mistakes of the original are marked in `Init_Heroes`: a roll of Lucky goes on into Agility, and the exceptions of Arcane Power are for the wrong heroes.
- `PickRandom`: up to 100 attempts for a free hero, 10 for others. When no champion is found, it goes on with any hero, but the attempts are not counted anew, so there is only one more. Priestess and Paladin need a book of Life, Black Knight and Necromancer one of Death. The old code gives up at once when there are 999 units; that is up to the caller.
- `CreateRandom`: up to 50 prefabs are tried, each one random number. A prefab is used only once in a game, also when it is gone; the module has to remember and save that. In the old code this is `_prefab_item_table`, which `ReadItems()` does not read. `_ITEMS[].cost` between half the limit and the limit.
- The random item tests its type for the number of powers **before** the type is rolled, so the original uses whatever was in memory (`Stack_Garbage()`). Here the type that was rolled decides: 4 powers for sword, mace, staff and wand, 3 for the rest. Compare only the cases where the old code happened to take the same number; `Set_Stack_Garbage_Seed()` makes them repeatable.
- A random item rolls all numbers in the order of the old code: cost limit, type, icon, then the powers. After 50 tries it stops only when it has at least one power.
- Cost: `it_Misc` pays double for the first 33 powers, spell charges cost 20 times the casting cost for each.
- Name: `+3 Sword of Fireball x2`. The icon decides between ring, amulet, cloak and so on. The name is cut in a strange way when it is too long; the comment at `Get_Item_Name` explains it.
- There are at most 132 items. Then `CreateRandom` has used its random numbers, but gives no ID. The slot of the old table is not the ID here.
- The old code keeps a removed item in memory with cost 0.

**Tests**

- Unit tests for every method, and `Serialize` with damaged data.
- `Roll` and `PickRandom` for 100 seeds against the old code, with the same random numbers after it.
- `CreateRandom` for all powers and cost limits, with `Set_Random_Seed()` before each, until the table is full.
- `Calculate` against `OldGameBridge::CreateItems()->Calculate()` for thousands of random designs, all types, icons and powers.

**Done when**, for both tasks, all of that passes with gcc and clang, without warnings, and the report says which old functions can go, and who changes these fields of the old tables directly (a list per field and file).

## Connecting

**Done:** the data. Loading calls `TakeOver()`, every write to `_UNITS` or to a hero in `_players` calls `Overwrite()`, `Adopt()` or `Forget()`, and heroes, items and vaults go through functions of the bridge. The direct writes in the table below still exist, but the module hears of them at once. `CreateRandomForBooks()` is for the merchant (`NEXTTURN`), who has 12 books of every realm.

**Done:** the numbers. Old code asks `GetUnitGoldUpkeep(Slot)`, `GetFame(Player)` and so on in `OldGameUnits.h`.

- It also asks about units that are not in the module: summoned in a battle, dead, or left in the slot behind the last one. So the functions of `IUnits` for upkeep, moves and hits also take an `FUnit`, and the bridge reads it from the slot when it has no ID. Never call the module with an ID that is not valid.
- A dead hero has no gear and no abilities there. In the tests, the recorded games and the battles nobody asks for one.
- `GetFame(Player)` is an `int16_t` as in the old code, so it is negative after a big loss. The module has about 65,000 then.
- The upkeep of a unit type is not in the data of the original, the old code calculates it when resources and game are loaded. `MakeUnitTypeTable()` does the same, because the module gets its table before.

**Done:** stacks. Old code asks `GetStackMoveFlags()`, `GetStackMovesLeft()` and `FindBoatRiders()` with a list of slots.

- `_unit_stack` and lists made earlier can have a dead unit, so these functions of `IUnits` also take units instead of IDs.
- For a stack of nobody the original gives Forester, Mountaineer and Sailing. The module gives nothing, the bridge keeps the old answer.

**Done:** the turn and the level. Old code calls `TrainUnits()`, `HealUnits()`, `RefreshUnitMoves()` and `UpdateUnitLevel(Slot)`. The last one is also asked for units that are not in the module, so `UpdateLevel()` also takes an `FUnit`.

- `TrainUnits()` and `HealUnits()` put the module into the order of the slots first, because each unit uses random numbers. They need a world without dead and recalled units, as the original would roll for them, too.
- A window in the middle of a loop of the module (`ShowNewLevel()`): the slots are older than the module there. So first `RefreshUnits()`, and only then write into a slot, because every write sends the whole slot. The window may change units in place, but nothing in it may create or remove one.
- The window for a new level wants the old level in the slot and adds 1 itself. The real level, which can be higher, is written after it. `LevelWindowTest` has the pictures as the old code drew them.

**Done:** mercenaries and Chaos Channels. Old code calls `RollMercenaries(Player)` and `ApplyChaosChannels(Slot)`. The latter is also asked for units that are not in the module, so it also takes an `FUnit`.

- `RollMercenaries(Player)` uses exactly one `Stack_Garbage()` for each call, also before turn 30: the garbage has a sequence of its own, and one more or less changes the game later.
- The 40-turn games never ask for mercenaries, and the tactical battles never use Chaos Channels. Only the tests and the recorded games do.

**Done:** new units. Afterwards the unit is in the slot `_units - 1`.

| Function | For |
|---|---|
| `CreateUnit` | everything on the map: monsters, raiders, mercenaries, heroes, summoned with an overland spell |
| `CreateUnitWithoutLimit` | the guards of a lair, and what is summoned in a battle (plane 9, not in the module) |
| `CreateUnit` with `FNewUnit` | what a town has finished, with Alchemy, Chaos Surge and Warlord. Towns asks through `IUnits::Create` |

- The limits count slots, also the dead ones, which the module does not have. So the bridge asks `HasRoomForUnit()` and then uses `Make()`, not `Create()`.
- What a new unit costs the town is in Towns (`TownTurn.cpp`). The town pays only when there is room, and settlers can empty it.
- The start of a road stays from an earlier unit in the slot, because it goes into the save.

**Done:** hiring. Old code calls `FindFreeHeroSlot(Player)`, `HireHero(Player, Type)` and `ResurrectHero(Player, Type)` in `OldGameHeroes.h`. Afterwards the hero is in the slot `_units - 1`. After the module the bridge does this:

- It keeps the start of a road in the slot, as for new units, and writes the name over the old one, because the bytes behind it are saved.
- `HireHero`: the name is always the one from `NAMES.LBX`, the module would take the one a person gave him. And the hero is free again until the caller calls `SetHeroGone()`: the window for hiring shows the mana of a caster only when his level in `_HEROES2` is not negative.
- `ResurrectHero`: a computer player gets the first name, and the level the hero had, without Warlord and Crusade.
- Without room (`HasRoomForUnit()`) the last unit becomes the hero, a bug of the original (`MakeLastUnitAHero`).

**Done:** lost units, and too many on a square. Old code calls `KillUnit(Slot, Loss)` and `FindWeakestOfTooMany(Slot)`.

- The unit leaves the module at once, its slot stays with owner and plane -1 until `Delete_Dead_Units()`. About 35 places rely on it, so this waits until Battle is connected.
- A recalled unit (owner 100) belongs to its wizard again before it is lost, because the gear of a hero is with him.
- Items of a dismissed hero and of The Chosen are removed by their slots, and the slots are emptied before `Remove()`: some spells have written 0 there, and the module would remove an item twice.
- `FindWeakestOfTooMany(Slot)` collects the stack in the order of the slots and asks `FindWeakest()`, because the module can have another order, and it cannot be sorted while there are dead or recalled units.
- `Evict_Unit` stays old code, because only World knows the land around. So do the functions behind `GetAt` and `CountAt`, whose callers use slots.

**Solved by the bridge:** dead units that keep their slot, and owner 100 and plane 9 in a battle. The first two traps matter again when old loops and battles use IDs.

**Traps for the next tasks**

- `Battle_Unit_Item_Stats()` adds the bonuses of a hero's items to the battle unit it gets, every time it is called. The `Unit_Has_..._Item` functions give it `global_battle_unit`, from which the unit window reads its numbers.
- The order in the module is not always the order of the slots: a unit of an old save that is moved from plane 2 to 0, or a dead slot that is used again, comes last in the module, but keeps its slot. After loading the orders are the same again. Where the order decides (`Heal`, `Train`, `FindWeakestOfTooMany`, `GetAt`), this can change the game. The functions for the turn sort the module by slots first (`SortModuleBySlots()`), `FindWeakestOfTooMany(Slot)` passes the stack in, and `GetAt` still has to.
- While a unit is recalled (owner 100), nothing may change it through the module: the slot is not refreshed, and what the module changed is overwritten at the end of the battle.
- `KillUnit` leaves the slot with owner -1 and plane -1 until `Delete_Dead_Units`; `Remove` closes the gap at once. Loops that kill while they count up (`AIDUDES`, `CONQUEST`, `Combat`), and arrays that keep slots, would skip units or hit the wrong one. `Evict_Unit_With_Message` reads the unit after its death.
- A battle keeps `battle_units[].unit_idx` and uses owner 100 (recalled) and plane 9 (summoned). `FUnit` has neither.
- Old code takes a new unit as `_units - 1`, also when `CreateUnit` has failed.
- The caller sets moves and `bIsFinished` for mercenaries, and makes room with `FindWeakestOfTooMany`.
- After a battle units only get experience. The level comes with the next `Train`, which also sends `FHeroReachedLevel`.
- The old arrays hold 9 units. More overwrites the stack.
- IDs of items do not follow the old slots: a slot is used again, an ID never. Slots 136 minus player, and 137, hold items that are still being enchanted, they are not in the module.
- `Remove` of an item also takes it out of every vault. The old code leaves the number there. `SetVaultItem` refuses items that do not exist.
- The limit of 999 units in `Pick_Random_Hero` is up to the caller.
- In the module, a renamed hero who comes back keeps his new name. The old code suggests the first one again, and so does the bridge.

**Direct writes of the old tables**

| What | Where |
|---|---|
| owner | `CONQUEST`, `EVENTS`, `Combat`, `AIDUDES` |
| experience, level | `Combat`, `Spells132`, `LVLMAKE`, `HIRE`, `NEXTTURN` |
| `Move_Failed`, `Draw_Priority` | `AIDUDES`; `MainScr`, `MainScr_Maps` |
| `_HEROES2` `Level` | `HIRE`, `Spells132`, `INITGAME` |
| `_ITEMS` | `Items`, `ItemScrn`, `ItemMake`, `SBookScr`, `INITGAME` |
| `Vault_Items` | `INITGAME`, `ItemScrn` (`Move_Item`, through a pointer) |
| `hero_names_table`, `_prefab_item_table` | `HIRE`; `ItemMake`, `INITGAME`; loading |

**Different from the old code on purpose**

- `CreateRandom` decides the number of powers by the type that was rolled. The old code asks for the type before it is rolled, so it depends on what was in memory. While the old code lives, the bridge gives the module the same answer (`RollFourPowers`), so the game has not changed.
- Spells from number 128 on cost what they should as spell charges. The old code reads their cost from memory before the table.
