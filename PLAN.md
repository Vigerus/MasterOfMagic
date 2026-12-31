# Magic: plan and status

For picking the work up again, also in a new Claude session. Last update: 2026-12-31. Rules for the code are in [CLAUDE.md](CLAUDE.md), building is in [README.md](README.md).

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
| `EMagePerk` | `MagePerks.h` |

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
| `585d0772` | A roll meant to clear an AI wizard's perks now gives it one extra perk instead (Normal and up) |
| `42094e0f` | With too many units, a town's new one sent somebody away where the last unit of all stood, and a person was told only from 999 units on |
| `7b1e7cef` | The window for a new hero's name loaded its background in every frame, until the memory was used up and the program stopped |
| `0f32b4c2` | The merchant offered what is in memory before the first item when there was no room for his |
| `54cc7c97` | In a battle, a path of more than 30 steps had X written over Y |
| `a76f23cb` | Setting up a battlefield cleared 30 of 26 city enchantments |
| `d43196cf` | Nightshade tried to dispel its own number of squares, and with 7 and more read the skill of a player that does not exist |
| `d2a9f0f7` | A computer player's Spell of Return that cost less than the skill never ended |
| `ee17bb8a` | The skill a spell used at the turn change was given back to the wizard (`Skill_Left` was unsigned) |
| `bb593b4a` | The cost of spell charges for spells from 128 on was read from memory before the table |

## Next

The architecture is built on `main` (the branch `modules` is merged and gone, 2026-12-31), since 2026-12-24 by **one agent at a time**: the architect writes a small task, one agent does it, the architect reviews and merges it (ARCHITECTURE.md, part 9). No new modules until Units, Towns and Battle part 1 are connected and the old functions they replace are gone.

| Module | State |
|---|---|
| [Wizards](Source/Wizards/CLAUDE.md), [Pathfinding](Source/Pathfinding/CLAUDE.md), [World](Source/World/CLAUDE.md) (lairs) | connected |
| [Units](Source/Units/CLAUDE.md) | connected: the module owns units, heroes, items and vaults, and the old tables are windows. Upkeep, food, fame, moves, hits, levels, how stacks move, training and healing between turns, new units, lost units, hiring heroes, mercenaries and Chaos Channels come from the module, the rest is still calculated by the old code |
| [Towns](Source/Towns/CLAUDE.md) | connected: owns `_CITIES`, `_city_queues`, `_FORTRESSES` and `capital_race`, which are windows now. What a town earns and where it comes from, its rebels, needed farmers, largest size and growth, what it can produce and what that costs, its queue, buying and selling, its turn (growth and finished products), what is forgotten at the end of a turn, and what a wizard gets from his towns, come from the module, the other rules still from the old functions. Tasks 10c and 11 replace them |
| [Battle](Source/Battle/CLAUDE.md), part 1: values, damage, attacks | written on the branch `module/battle`, tests not complete, not merged |

**Pause since 2026-12-25, until the week after.** Everything is merged and tested, no task is open, and the game can be played. It goes on with 10c when Łukasz has decided about the outposts (below), otherwise with 11. What is worth a try by hand meanwhile: some turns with several towns, buying and selling, the Grand Vizier, settlers and outposts, the item screen, heroes, battles.

**The next tasks, in this order.** One is started when the one before is merged. The later ones may be cut again. For all of them: the tests pass with gcc and clang, the recorded games, the 40-turn games and the tactical battles are the same as before, no new warnings, documents up to date.

| # | Task | Done when |
|---|---|---|
| 10c | **Towns: outposts.** Waits for Łukasz (below) | `All_Outpost_Population_Growth` is gone |
| 11 | **Towns: founding, conquering, destroying** | `Create_Outpost`, `Change_City_Ownership`, `Destroy_City` and `Apply_Damage_To_City` keep only what is not about the town |
| 12 | **Battle part 1: finish and merge.** Unit tests, mistakes on purpose, speed | the "done when" of its `CLAUDE.md`, and `module/battle` is in `main` |
| 13 | **Battle: values.** | `Load_Battle_Unit`, `Battle_Unit_Regular_Stats`, `Battle_Unit_Special_Stats`, `Battle_Unit_Moves2` and `Calc_Battlefield_Bonuses` call the module, the functions behind them are gone |
| 14 | **Battle: damage and attacks** | the same for resistance, defense, damage of spells, healing and attacks. The old code only draws |
| 15 | **Units: no dead slots.** Waits for 14, because a battle keeps the slots of its units until the end, and loops of the computer players kill while they count up | a dead unit leaves `_UNITS` at once, `Delete_Dead_Units` is gone |

**The shape of the modules is discussed with Łukasz first** (2026-12-25), one after the other, before anything is built. This comes before the tasks above.

- Heroes: done, `FHeroRoster` with all three lists. Still open: name, slot and items move from `FUnit::Hero` to `FHero`.
- Battle: `UBattle` is one battle with attacks on units and walls, `UBattleSubsystem` holds the battles, the rules are free functions. The game does not use it yet. Next: turns and movement, spells (header in `Source/Battle/CLAUDE.md`), the result. This replaces tasks 12 to 14.
- Actions: they go to `IGameServer`, and only the server changes something (ARCHITECTURE.md, "Actions"). So a town knows no purse: `Execute(FBuyProduct)` takes the gold and calls `FTown::CompleteProduction()`.
- Towns: `ITowns` goes. A town is an object with behaviour (`FTown`), all towns are in one list for the world (`FTownList`), a wizard's towns are a view of it. The world comes in as a read-only parameter (`FWorldView`) instead of `FTownInput`. The turn is a piece of its own (`TownTurn`) without callbacks: it returns what happened. It runs town by town, and the caller acts after each one, because what happens to a town changes the next one.
- The order, each step small enough for a review on GitHub: 1. the heroes are finished; 2. `FTown` and `FWorldView`, only the calculations; 3. the first complete action, `FBuyProduct`, from the button of the town window through `FLocalGameServer` and back; 4. the other actions of a town, then `TownTurn`.
- After that: `IUnits`, `IItems`, `IWizards`, `ILairs`, the pathfinders.
- One session per game (2026-12-31): Continue, Load and New Game create it, instead of the start of the program. Three small steps:
    1. `FGameSettings` has `PlayerCount` and `HumanCount`: done.
    2. `Newgame_Control()` and `Load_Screen()` only choose. `StartNewGame()` and `LoadGame()` in `OldGameStart.h` create and load the game, for Continue, too: done.
    3. The loop is in `FGameInstance`. `RunOldScreen()`, the old `switch`, runs one screen and returns what comes next (`FNextStep` in `NextStep.h`), and never gets `ISession`: done. `FNextScreen` is empty as long as old files write `current_screen`. In the main menu there is no session. After a failed load the old session goes on. A session that loads a save starts with the default `FGameSettings`, and loading overwrites them, so `SetSettings()` stays until the new save format (step 8).
    - `FNextStep` is in `Public` of Game until GameUI starts, because no new module starts before Units, Towns and Battle part 1 are connected. `IScreen` and the stack of screens come with Load/Save (step 12).

**Decided for Towns** (tasks 8 to 11)

- A town that is too full: `Grow` calls `HasNoRoom` with the unit that has to go, and the caller moves or removes it. Until World knows the land around, that caller is the old `Send_Unit_Away`.
- Not decided: `All_Outpost_Population_Growth` looks at the square with the number of the town. From town 25 on that is behind its list, so the original read any memory, and ReMoM takes numbers from `Stack_Garbage_Range()`. The module takes the squares of the outpost there, as it was meant. That changes the games, also the recorded ones. Until Łukasz has answered, the whole function stays old. The suggestion is to connect it then with the numbers of ReMoM first, to prove that all the rest is the same, and to take the clean way in a commit of its own.
- Too many units (over 950 for a computer player, over 980 for a person): what a town finishes is lost, nobody has to leave for it, and a person gets the message "Maximum number of units exceeded" (Łukasz, 2026-12-25).
- 9 units on the square already: the weakest one moves to a square beside the town, or is lost, as in the original (Łukasz, 2026-12-25).
- After every change through the module comes `RefreshTowns()`, before old code runs on.
- The entry of a wizard without a fortress stays in the capitals.
- The old functions change farmers when they are only asked. The module follows, but its own functions that only answer do not change the town.

| Step | State |
|---|---|
| 0 Enum names | done; the compiled code is the same except for the names in assert and log texts |
| 1 Safety net | done: `Source/Tests` with 3 recorded games of 60 turns and 5 screens |
| 2 Foundation | done; the program runs through `FGameInstance`, which creates a session for each game |
| 3 Pilot: lairs | done: the module owns the lairs, nothing in it draws or waits for input. `_LAIRS` is still there, but only for reading |
| 4 to 8, 10, 11, 14 | see ARCHITECTURE.md |
| 9 Hotseat | decided on 2026-12-24, comes after 8 |
| 12 UI | decided on 2026-12-24; starts with the widgets and Load/Save, after Units, Towns and Battle part 1 are connected |
| 13 Network | not now |

**Order of the modules after that**

| # | Module | Why here |
|---|---|---|
| 1 | Battle, parts 2 and 3: turns, movement and spells; the battle as a whole | needs only a setup. The longest |
| 2 | World: nodes, terrain, roads, exploration, monsters | needs Units; the map generator at the end |
| 3 | Diplomacy | small, needs Wizards |
| 4 | Spells | last, because spells reach into all others |
| | Session: turns, actions, views | by the architect, in between, with every module that is connected |

**Decisions of the architect**

- Wizards depends on nothing, and dependencies only go one way (ARCHITECTURE.md, part 2). `IWizards` therefore gets power sources and income from towns and heroes as numbers.
- Static data goes to a module as a `const` table in its constructor (`FUnitTypeTable`, `FSpellTable`), with only the fields that are used. The bridge fills them from the old tables.
- Old and new side by side: `OldGameBridge` in Game. See its [CLAUDE.md](Source/Game/CLAUDE.md).
- A connected module owns its data. The old global keeps its place and size, but writing to one of its fields goes to the module (`TOldWizardField`). Tried with Wizards: about 270 places in 26 files write these fields, and only about 45 lines had to be changed (pointers to a field, and text output). When few places write a table, it becomes `const` instead, and changes go through functions (`_LAIRS`, `_HEROES2`, `_ITEMS`).
- The windows cost time, because every write tells the module about the whole unit or town. Processor time of 120 computer turns (Debug, gcc): 11.5 s after Units was connected, 23 s from task 2 on, because every question about a unit went through all of them, and 11.7 s since that is gone (2026-12-25). After task 9b it is 8 % more work than after Units was connected (counted instructions). `UpdateTown()` is about 10 % of it, the land for each question about a town included. A fifth of the time is the log: `get_datetime()` sets the time zone anew for every line. Measure when a module is connected.
- An old function that a module replaces is removed when the module is connected, and so are the tests that compare with it. The unit tests and the recorded games stay.
- Magic realms are plain numbers in the `sbr_` order in the new interfaces, until `ERealm` is decided.
- Overland enchantments belong to Spells, but Units needs them. They are passed in as `FOverlandEnchantmentSet`, a plain set.
- All static data is in one `FStaticData`, created by `FGameInstance`.
- Every wizard remembers which lairs it has found, not only the person. The old code writes this only for player 0.
- The old code can play only one game per process, so every test that uses it runs in its own (CTest does that).

- Modules that are not connected yet go into the session as old code behind their interface (`FOldModules`), so the first connected ones already work with the real world.
- Every bug and every strange detail of the original stays when a module is connected. What is found on the way is on the list below.

**Must be solved before the modules are saved** (step 8, the new save format; until then only tests call `Serialize`):

- `FUnit::Serialize` refuses a `RoadStart` outside the map, and units of the old game have that, because the old code never sets it. Then saving fails, and it also changes the living units: a hero lost his type. So: a unit without a road has no start of a road, and an archive that saves never writes into the data.

**Turning more defines into enums is paused.** When it continues, the magic realms are next, with one open question: they exist in two orders, `sbr_` (Nature, Sorcery, Chaos, Life, Death; about 700 uses) and `mr_` (Chaos, Death, Life, Nature, Sorcery; about 110 uses), and the data files and saves use both. The suggestion is one `ERealm` in the `sbr_` order, with one function that converts from the other. Not decided.

About 1470 comments marked `OGBUG` describe original bugs. Each is a candidate for a fix.

**Decided by Łukasz on 2026-12-25: these are to be fixed.** Each in a commit of its own, with a test. Details in the list below.

- **Next, with the module they belong to, or before:**
    - Too many units: a hero always gets in, and does not count for the limits of 950 and 980. Nobody else becomes the hero. Only when the table itself is full nobody comes.
    - Fame stops at 0. Cruel Unminding takes up to 10 %. Resurrection finds dead heroes, and they do not offer themselves. `Raze_Check` gets the right town and player.
    - The last people of a town with a fortress never leave as settlers. Other towns can still be emptied.
    - Outposts count the minerals around them (task 10c).
    - The 3 power belong to the Alchemists' Guild, not to the Animists' Guild (also in the wiki of the game).
    - Random items: 3 or 4 powers by a real roll of the dice.
    - Legendary heroes give fame. The mana upkeep of The Chosen is only for The Chosen. Ghosts and units in Wraith Form need no ship. Spells that take the items of a hero write -1 into the slots.
    - Computer players: war because of the Spell of Mastery, spell scores of 200 and 250, dead guards of lairs, heroes in slot 19 cast their own spells, The Chosen is not a spearman.
    - Lairs: guards 2 of 5 Death, 2 of 5 Chaos, 1 of 5 Nature. The value of an item limits what is found, and a spell in a tower lowers the budget. The book of a tower is of any realm. Famous gives its fame at once, Infernal and Divine Power look at the books of the opposite realm.
    - Swimmers with one forester or mountaineer. The power of banished wizards. Chaos Rift and outposts. The owner of an enchantment on a town.

**Known bugs, not fixed:**

- `TownTurn.cpp`, `FinishUnit`: when the last people of a town leave as settlers, it goes on with the same index. That is the next town then, which loses its production, or its queue moves on.
- `TownTurn.cpp`, `HaveSettlersToStay`: the last people may not leave a capital, but it only looks at towns that belong to nobody. So a wizard's town can be lost although the fortress is there.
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
- `LairRewards.cpp`: the perk Famous gives no fame at once, Infernal and Divine Power come without a look at the books of the opposite realm, and the book from a tower is always one of Nature.
- `LairRewards.cpp`: books and perks are counted twice, so the message about the treasure can end with a comma where an "and" belongs.
- `LairSubsystem.cpp`: a lair remembers two kinds of guards. When a battle leaves a third one, it is gone.
- `AIMOVE.cpp`, `AI_Evaluation_Map`, and `AIDATA.cpp`: `guard1_count > 0` also counts guards that are dead, because the number at the start is in the same byte.
- `OldGameHeroes.cpp`, `MakeLastUnitAHero`: when there are too many units for a new one, the last unit becomes the hero. Reached by an offer, a prisoner, and Resurrection of a computer player, which only stops at 980 units instead of 950. When that unit is no hero type and dies later, the program stops with an assert in `HeroSubsystem.cpp` (`SetHeroLost` for a type that is no hero); without asserts it writes behind the heroes.
- `Spells132.cpp`, `Cast_Resurrection`: when nobody can be brought back, the Dwarf is marked as gone. Its limit for a person (950 units) never matters, because 980 is tested first.
- `UnitSubsystem.cpp`, `ApplyChaosChannels`: a unit with a ranged attack can not get the armor. Probably meant for the breath.
- `Combat.cpp`, end of a battle: a recalled unit that finds no room and dies gets the owner 100 all the same, and later its wizard again, on plane -1. From reading the code.
- `Spells132.cpp`, `Apply_Chaos_Rift`: destroys an outpost at once, whatever its chance is, because `Apply_Damage_To_City` takes a town without people for a destroyed one. The next town then loses its turn.
- `City_ovr55.cpp`, `City_Check_Production`: when a town has no product yet (-4), it reads the needed buildings from memory before the table. If it then finds one missing in a town of a person, `City_Cancel_Production` notes the product as -(-4), so the message would say that building 4 is finished. From reading the code. Goes with task 11, where the module takes over.
- `TownValues.cpp`, `CalculatePower`: a town gets 3 power for an Animists' Guild and none for an Alchemists' Guild. Probably a mistake of ReMoM, which has it so since its first version (`3ff36747`, 2023-11-15), long before Magic: the building table of the game gives the 3 to the Alchemists' Guild, and the window with the details shows it there. The table is only a hint, it also has numbers that the game does not use. Certain only with a look into the original program (`WIZARDS.EXE`), which is not in `Original`.
- `ProdScr.cpp`, `City_Race_Can_Unlock_Building`: reads `bldg_list[-1]` for "no building", so what the production window shows under "Allows" depends on what is on the stack. The test for it sets the requirements of building 0 to 0 instead of -1.
- `City_ovr55.cpp`, `City_Screen_Draw_Resource_Icons`: drawing the gold row adds its field for the upkeep again, so a click on the upkeep never opens its window.
- `Outpost.cpp`, `Outpost_Screen`: asks whether an enchantment shall be turned off, but the call that does it is missing. A gap of ReMoM.
- `City_ovr55.cpp`, `Build_City_Enchantment_List`: takes the owner of the town as the owner of every enchantment. So a person can turn off a hostile Famine in his town, but not his own in the town of an enemy.
- `City_ovr55.cpp`, `Destroy_City`: does not correct `Population_Boom_Data` in the events, the number of a town. When a town before it goes, another town gets the boom. `ReadTownInput()` in the bridge does the same. From reading the code.
- `UnitValues.cpp`, `GetManaUpkeep`: the test for The Chosen (`type & 0x22`) also hits other heroes and many normal units, which then cost mana as well as gold.
- `StackMoves.cpp`, `NeedsShip`: ghosts and units in Wraith Form still need a ship.
- `HIRE.cpp`: a prisoner first arrives in the fortress. When it is full, somebody has to leave, possibly the hero.
- `UnitValues.cpp`, `GetEnchantmentUpkeep`: as the old loop, it counts nothing after the first missing one, and most enchantments cost no mana. Maybe a mistake of ReMoM, not of the original.
- `UnitValues.cpp`, `GetTotals`: the fame of legendary heroes was commented out in the old code, so they give none. A mistake of ReMoM.
- `KillUnit` (`OldGameUnits.cpp`) and `ReleaseHero` in Units: a dead hero keeps a positive level, but `Cast_Resurrection` looks for negative ones, so Resurrection finds nobody, and dead heroes offer themselves again. Probably a mistake of ReMoM: the old `Hire_Hero` expected a negative level.
- `Items.cpp` and others: spells that take the items of a hero write 0 instead of -1 into the slots, so the hero carries the item in slot 0.
- `Combat.cpp`, `End_Of_Combat` and `Combat_City_Capture`: fame is unsigned, so losing more than there is gives about 65,000 instead of 0.
- `Combat.cpp`, `Combat_City_Capture`: town and player are swapped when `Raze_Check` is called, so computer players decide about the wrong town.
- `Spells129.cpp`, `Apply_Cruel_Unminding`: a loop runs `while(ctr > count)` from 0, so never: the casting skill drops to almost nothing instead of by up to 10%.
- `Fonts.cpp`, `Set_Font_Colors_15`: reads 16 colours, but `Main_Screen_Draw_Summary_Window` gives it 4 and `Draw_Unit_StatFig` 2, so the rest of the block gets what is in memory behind them.
- `STU_UTIL.cpp`, around line 150: gives `putenv()` a text that only lives as long as the function. Whoever reads the environment later, for example SDL at the start, reads memory that is used again.
- `MainScr.cpp`, `Draw_Unit_StatFig`: the map can still show a unit that died in the same turn. Its owner is -1, so its banner is read from memory before `_players`. Found when a computer player fights at a lair.
- `LVLMAKE.cpp`: the hotkey of the window for a hero's new level is the text `0x1B` instead of the character, so the key 0 closes it and Esc does not. A mistake of ReMoM.
- `Fields.cpp`: `Enable_Cancel` and `Disable_Cancel` do the opposite of their names.

**Not checked in the game yet:** nobody has played the game since `1ab8fa02`. Visual Studio builds `main` with `/W4 /WX` since 2026-12-24, and the tests run there as well, but no test opens most of the windows. Nobody has listened to the scream or looked at the troll houses.

## How changes are checked

- **Always:** build and run the tests (`ctest`, or `RUN_TESTS` in Visual Studio). They found a changed unit limit and a text moved by one pixel when tried. They need the original game in `Original` and are skipped without it.

- **A change that must not alter anything** (renames, enums): build before and after with the same options on Linux and compare the `.o` files. They must be identical, or every difference explained. `-fmacro-prefix-map` keeps paths out of them.
- **Data tables:** compare with the player's own LBX files, the original bytes noted in comments, or the [wiki](https://masterofmagic.fandom.com/wiki/List_of_Heroes).
- **A change in behaviour:** ReMoM's `src/DeMoM.c` and `src/Game_Save_Dump.c` compile against Magic's libraries after small edits (include names, renamed identifiers). Its `--ai-dead-units` mode loads `assets/SAVECMBT.GAM` and runs an AI turn; adding calls there runs any function on a real game. The usual check was 40 AI turns from 3 random seeds, before and after; the recorded games in Tests do the same now.
