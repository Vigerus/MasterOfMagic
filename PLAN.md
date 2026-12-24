# Magic: plan and status

For picking the work up again, also in a new Claude session. Last update: 2026-12-24. Rules for the code are in [CLAUDE.md](CLAUDE.md), building is in [README.md](README.md).

## Goal

Turn the ReMoM fork into a modern C++ game in its own repository: logic, drawing and network separated, no globals, playable alone and in hotseat (the network comes later, not now), with AIs that play fair. It must keep looking exactly like the original. Matching the original program is no longer a goal: original bugs get fixed.

**How it is going to be built is in [ARCHITECTURE.md](ARCHITECTURE.md)**, with the steps in part 9 and the rules of each module in `Source/<Module>/CLAUDE.md`.

## Decisions

- Magic has its own settings and saves. Original and ReMoM saves are not supported.
- The player's original game goes to `Original` (ignored by git), Magic's own LBX files are in `Data`.
- SDL3 only, C++20, CRLF line endings, 4 spaces.
- Tests come with step 1 of the architecture, with GoogleTest. Other helper tools from ReMoM come over when needed.
- No layouts, renames or fixes that change how the game plays without asking first.
- Hotseat is the furthest goal for now. Network, server and lobby are not built, only not prevented (2026-12-24).
- A new screen or window needs a picture approved by Łukasz before any code (ARCHITECTURE.md, part 4).
- Łukasz pushes to GitHub himself. Work is delivered as local commits on `main`, one per change.

## Done

**Project:** own repository, solution generated in the root folder, all code as `.cpp`, dead files removed, modules laid out as in Unreal (`Source/<Module>/Public` and `Private`): Defs, Core (was STU), Platform, Engine (was MoX), Game (was MoM), Magic (the program).

**Shared defines:** collected in `Source/Defs/Public` (`WorldDefs.h`, `TownDefs.h`, `UnitDefs.h` and so on).

**Enums:** each has its own header there, with a `ToIndex()` for array indexes. The fields that hold the values are still plain integers.

| Enum | Header |
|---|---|
| `EUnitType` | `UnitTypes.h` |
| `ERace` | `Races.h` |
| `EBuilding` | `Buildings.h` |
| `ESpell` | `Spells.h` |
| `EOverlandEnchantment` | `OverlandEnchantments.h` |
| `ECityEnchantment` | `CityEnchantments.h` |
| `ERetort` | `Retorts.h` |

**Bugs fixed since the split from ReMoM** (ReMoM still has them):

| Commit | Fix |
|---|---|
| `86e5330c` | Elven Archer and Knight had each other's name |
| `3fad9b1f` | The AI did not count troll towns as Myrran |
| `878b71e6` | Race table: Klackon and Lizardman buildings, Troll houses |
| `ce9de505` | Combat AI used a random unit or leftover memory as its gathering point |
| `1fc02110` | Dead units counted as enemies in the AI turn |
| `ab683682` | The conquest scream restarted 8 times, and tried to play with sound effects off |
| `c36a0829` | Hero spells numbered 128 and up were lost (Witch, Priestess, Necromancer, The Chosen) |
| `af89aaf3`, `753f832b` | The AI reacted to Fire Elemental instead of the Spell of Mastery |
| `522544b6` | AI wizards on Hard and Impossible could lose a summoning spell they knew |
| `e9ae41e8` | Stream of Life and Gaia's Blessing did not calm unrest |
| `3689bb7d` | Sorcery, Chaos and Life Ward were always dispelled |
| `585d0772` | A roll meant to clear an AI wizard's retorts now gives it one extra retort instead (Normal and up) |

## Next

The architecture is built by an architect agent and up to three module agents at a time, on the branch `modules` (ARCHITECTURE.md, part 9). `main` stays as it was until then. The architect's first part is done: steps 0 to 2, GameApi, and all rules modules as skeletons. **Next: the first three modules.** The tasks are in the `CLAUDE.md` of the modules. [Wizards](Source/Wizards/CLAUDE.md), [Pathfinding](Source/Pathfinding/CLAUDE.md) and [World](Source/World/CLAUDE.md) (lairs) are finished, merged and connected. [Units](Source/Units/CLAUDE.md) (units, heroes, items) is finished and merged, but not connected. [Towns](Source/Towns/CLAUDE.md) and the first part of [Battle](Source/Battle/CLAUDE.md) (values, damage, attacks) are ready to start, at the same time.

| Step | State |
|---|---|
| 0 Enum names | done; the compiled code is the same except for the names in assert and log texts |
| 1 Safety net | done: `Source/Tests` with 3 recorded games of 60 turns and 5 screens |
| 2 Foundation | done; the program runs through `FGameInstance`, which creates a session that is not used yet |
| 3 Pilot: lairs | done: the module owns the lairs, nothing in it draws or waits for input. `_LAIRS` is still there, but only for reading |
| 4 to 8, 10, 11, 14 | see ARCHITECTURE.md |
| 9 Hotseat | decided on 2026-12-24, comes after 8 |
| 12 UI | decided on 2026-12-24; one UI agent starts after lairs, Pathfinding and Wizards are connected, with the widgets and Load/Save |
| 13 Network | not now |

**Order of the modules** (three agents at a time, one slot is for the UI agent as soon as the first three are connected)

| # | Module | Why here |
|---|---|---|
| 1 to 3 | World: lairs, Pathfinding, Wizards | decided |
| 4 | Units, in two tasks: units, and heroes with items | almost everything needs it; large |
| 5 | Battle, in three parts: rules of units and attacks; turns, movement and spells; the battle as a whole | needs only a setup, so it can run next to everything else, and it is the longest |
| 6 | Towns | needs Wizards and Units |
| 7 | World: nodes, terrain, roads, exploration, monsters | needs Units; the map generator at the end |
| 8 | Diplomacy | small, needs Wizards |
| 9 | Spells | last, because spells reach into all others |
| | Session: turns, actions, views | by the architect, in between, with every module that is connected |

**Working in parallel:** each module agent works in a clone of its own, on a branch from `modules` (`module/lairs` and so on), and writes only in its two folders, so merging has no conflicts. The architect merges and connects one module at a time.

**Decisions of the architect**

- Wizards depends on nothing, and dependencies only go one way (ARCHITECTURE.md, part 2). `IWizards` therefore gets power sources and income from towns and heroes as numbers.
- Static data goes to a module as a `const` table in its constructor (`FUnitTypeTable`, `FSpellTable`), with only the fields that are used. The bridge fills them from the old tables.
- Old and new side by side: `OldGameBridge` in Game. See its [CLAUDE.md](Source/Game/CLAUDE.md).
- A connected module owns its data. The old global keeps its place and size, but writing to one of its fields goes to the module (`TOldWizardField`). Tried with Wizards: about 270 places in 26 files write these fields, and only about 45 lines had to be changed (pointers to a field, and text output).
- An old function that a module replaces is removed when the module is connected, and so are the tests that compare with it. The unit tests and the recorded games stay.
- Magic realms are plain numbers in the `sbr_` order in the new interfaces, until `ERealm` is decided.
- Overland enchantments belong to Spells, but Units needs them. They are passed in as `FOverlandEnchantmentSet`, a plain set.
- All static data is in one `FStaticData`, created by `FGameInstance`.
- Every wizard remembers which lairs it has found, not only the person. The old code writes this only for player 0.
- The old code can play only one game per process, so every test that uses it runs in its own (CTest does that).

- Modules that are not connected yet go into the session as old code behind their interface (`FOldModules`), so the first connected ones already work with the real world.
- Every bug and every strange detail of the original stays when a module is connected. What is found on the way is on the list below.

**Turning more defines into enums is paused.** When it continues, the magic realms are next, with one open question: they exist in two orders, `sbr_` (Nature, Sorcery, Chaos, Life, Death; about 700 uses) and `mr_` (Chaos, Death, Life, Nature, Sorcery; about 110 uses), and the data files and saves use both. The suggestion is one `ERealm` in the `sbr_` order, with one function that converts from the other. Not decided.

About 1470 comments marked `OGBUG` describe original bugs. Each is a candidate for a fix.

**Known bugs, not fixed:**

- `Combat.cpp`, setting up the battlefield: clears 30 city enchantments, the array has 26.
- `DIPLOMAC.cpp`, `Change_Relations`: the war roll for the Spell of Mastery tests `ESpell::EarthLore`.
- `AISPELL.cpp`: `have_the_chosen` tests for Barbarian Spearmen, not The Chosen.
- `AISPELL.cpp`: `target_spell_scores` is `int8_t`, so scores of 200 and 250 turn negative.
- `Combat.cpp`: a hero in battle unit slot 19 is not offered its own spells by the AI.

- `NEXTTURN.cpp`, `Players_Apply_Magic_Power`: a banished wizard gets the mana, research and skill of the wizard before.
- `MOM_SCR.cpp`, `Reset_Game_State`: `hero_names_table` (experience of lost heroes) and probably data of the computer players are not reset, so a second new game in the same run depends on the first.
- `OldGamePathfinding.cpp`, `CombineMoveCosts`: a stack that swims and has a forester or a mountaineer (not both) can not cross water, and looking for its path makes most of the sea of that plane impassable for all swimmers, for good and in the save.
- Pathfinding: on the map no path enters the top or bottom row, in a battle none enters the last two rows.
- `CMBTAI.cpp`, `Do_Auto_Unit_Turn`: looks for a way to a town square on costs that the search before has damaged, so it may pick another square.
- `LairGenerator.cpp`: guards of caves, dungeons, keeps and monster lairs are always creatures of Nature. They should be of Death (2 of 5), Chaos (2 of 5) or Nature.
- `LairGenerator.cpp`: a common spell in a tower raises the budget for its treasure instead of lowering it, and guards found with the last of 200 rolls are not used.
- `LairRewards.cpp`: the value of an item in a lair is used as its power, so it never limits what the item is worth.
- `LairRewards.cpp`: the retort Famous gives no fame at once, Infernal and Divine Power come without a look at the books of the opposite realm, and the book from a tower is always one of Nature.
- `LairRewards.cpp`: books and retorts are counted twice, so the message about the treasure can end with a comma where an "and" belongs.
- `LairSubsystem.cpp`: a lair remembers two kinds of guards. When a battle leaves a third one, it is gone.
- `AIMOVE.cpp`, `AI_Evaluation_Map`, and `AIDATA.cpp`: `guard1_count > 0` also counts guards that are dead, because the number at the start is in the same byte.
- `Spells132.cpp`, `Hire_Hero`: does not notice when there are too many units for a new one, and makes the last unit the hero.
- `Spells132.cpp`, `Cast_Resurrection`: when nobody can be brought back, the Dwarf is marked as gone. Its limit for a person (950 units) never matters, because 980 is tested first.
- `Spells129.cpp`, `Apply_Chaos_Channels`: a unit with a ranged attack can not get the armor. Probably meant for the breath.
- `CITYCALC.cpp`, `Unit_Mana_Upkeep`: the test for The Chosen (`type & 0x22`) also hits other heroes and many normal units, which then cost mana as well as gold.
- `MainScr.cpp`, `Army_Boatriders`: units in Wraith Form still need a ship.
- `ItemMake.cpp`, `Get_Item_Cost`: the number of a spell is a signed byte, so the cost of spell charges for spells from 128 on is read from memory before the table.
- `NEXTTURN.cpp`, the merchant: when there is no room for an item, `Make_Item` gives -1, and `_ITEMS[-1]` is read.
- `HIRE.cpp`: a prisoner first arrives in the fortress. When it is full, somebody has to leave, possibly the hero.
- `Combat.cpp`: there is room for 30 steps of a path in a battle. After that X is written over Y.
- `CITYCALC.cpp`, `Unit_Mana_Upkeep`: the loop shifts to the next enchantment only after one that is set, so it counts nothing after the first missing one, and most enchantments cost no mana. Maybe a mistake of ReMoM, not of the original.
- `CITYCALC.cpp`, `Player_Fame`: the fame of legendary heroes is commented out, so they give none. A mistake of ReMoM.
- `CITYCALC.cpp`, `Kill_Unit`: a dead hero keeps a positive level, but `Cast_Resurrection` looks for negative ones, so Resurrection finds nobody, and dead heroes offer themselves again. Probably a mistake of ReMoM: `Hire_Hero` expects a negative level.
- `Items.cpp` and others: spells that take the items of a hero write 0 instead of -1 into the slots, so the hero carries the item in slot 0.
- `Combat.cpp`, `End_Of_Combat` and `Combat_City_Capture`: fame is unsigned, so losing more than there is gives about 65,000 instead of 0.
- `Combat.cpp`, `Combat_City_Capture`: town and player are swapped when `Raze_Check` is called, so computer players decide about the wrong town.
- `NEXTTURN.cpp`, `All_Players_Apply_Spell_Casting`: the cost that is left and the skill that is left are unsigned but tested for less than 0. A Spell of Return that costs less than the skill never ends, and the skill used at the turn change is not taken off.
- `Spells129.cpp`, `Apply_Cruel_Unminding`: a loop runs `while(ctr > count)` from 0, so never: the casting skill drops to almost nothing instead of by up to 10%.
- `Fields.cpp`: `Enable_Cancel` and `Disable_Cancel` do the opposite of their names.

**Not checked in the game yet:** all changes after `1ab8fa02` have only been compiled and tested on Linux, the new modules and tests as well. Visual Studio may find warnings that gcc and clang do not. The last Windows build seen is from 2026-12-23 20:22. Nobody has listened to the scream or looked at the troll houses.

## How changes are checked

- **Always:** build and run the tests (`ctest`, or `RUN_TESTS` in Visual Studio). They found a changed unit limit and a text moved by one pixel when tried. They need the original game in `Original` and are skipped without it.

- **A change that must not alter anything** (renames, enums): build before and after with the same options on Linux and compare the `.o` files. They must be identical, or every difference explained. `-fmacro-prefix-map` keeps paths out of them.
- **Data tables:** compare with the player's own LBX files, the original bytes noted in comments, or the [wiki](https://masterofmagic.fandom.com/wiki/List_of_Heroes).
- **A change in behaviour:** ReMoM's `src/DeMoM.c` and `src/Game_Save_Dump.c` compile against Magic's libraries after small edits (include names, renamed identifiers). Its `--ai-dead-units` mode loads `assets/SAVECMBT.GAM` and runs an AI turn; adding calls there runs any function on a real game. The usual check was 40 AI turns from 3 random seeds, before and after; the recorded games in Tests do the same now.
