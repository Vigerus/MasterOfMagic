# World

The map: terrain, minerals, nodes, lairs, towers, roads, and what each wizard has explored.

The whole picture is in [ARCHITECTURE.md](../../ARCHITECTURE.md). These are the rules for this module.

**First part: lairs.** The interface `ILairs` is complete, `FLairSubsystem` is a skeleton. Nodes, terrain, towers, roads, exploration and the monsters from `AIDATA` get interfaces of their own later.

**May use:** The rules group. That is Defs, Core, GameApi and the `Public` headers of World, Pathfinding, Units, Towns, Wizards, Spells, Battle, Diplomacy and Session.

## Rules

- Each feature is a subsystem of its own: `FLairSubsystem`, `FNodeSubsystem`, ...
- Exploration is stored per wizard.
- Other modules ask by position or ID and never see the arrays.
- No drawing, no input, no waiting for anything except an answer from `IPlayerDecisions`.
- `Public` has interfaces, plain data and the function that creates the module. Classes are in `Private`.
- Data is private. It is saved and loaded with `Serialize(FArchive &)`, which works both ways.

## Comes from the old code

`Lair`, `Terrain`, `Roads`, `MAPGEN`, `WZD_o143`, `Explore`, the monsters and raiders in `AIDATA`.

## Task

`FLairSubsystem`, all of `ILairs.h`.
**Working on it:** write only in `Source/World/Private` and `Source/Tests/Private/World`. Something is missing in `Public`, GameApi, CMake or the bridge? Ask the architect, do not work around it. How to compare with the old code is in [Tests](../Tests/CLAUDE.md). Bugs of the original are kept, noted in one short comment `// Original bug: ...`, and reported.

**Replaces**

| New | Old |
|---|---|
| `FindAt`, `Find`, `GetAll` | `Lair.cpp`: `Square_Has_Lair` |
| `Enter` | `Lair.cpp`: `Lair_Combat` without its windows, `Lair_Generate_Treasure`, `EZ_SpecialTreasure`, `Lair_Magic_Realm`, `Lair_Loot_Gold_And_Mana`, `Lair_Clear`; the lair parts of `End_Of_Combat` in `Combat.cpp` (three blocks with `cnv_Lair`) |
| `Generate` | `MAPGEN.cpp`: `Generate_Lairs`, `Create_Lair`, `Set_Upper_Lair_Guardian_Count` |
| `HasRoomForRuins`, `AddRuins` | `Combat.cpp`: the entry search and the last part of `Rampage_Combat_City` |

Not part of it: all windows and texts (`Do_Lair_Confirm`, `Lair_Confirm`, `Lair_Treasure_Popup`, `An`, `Add_Comma_Or_And`), what happens to the moving units afterwards (`Move_Units`), `Make_Monsters`, and the roll whether ruins are made at all.

**`Enter`, in this order** (it decides the random numbers):

1. Ask `EnterLair`, with the first kind of guards if `Guards[0].Count > 0`. Without guards the answer is ignored. Then the wizard is in `FoundBy`, also after a no, and `FLairFound` is sent.
2. If `Guards[0].Count > 0`: `FightMonsters`, then the wizard is in `FoughtBy`. (Only the first kind decides, as in the original.)
3. Lost: put the survivors back as `End_Of_Combat` does. Counts to 0 first, then one unit after the other: first kind, second kind, otherwise it becomes the second kind if that one had nobody before the battle (`Count` and `InitialCount` + 1), otherwise it is lost. Then an empty first kind takes over the second one, which becomes Gargoyles with 0. `Lost`.
4. Won: roll the reward as `Lair_Generate_Treasure`: items, spell or specials, prisoner. Then `FLairCleared`, gold and mana, the prisoner (`AcceptPrisoner`, then `AddPrisoner`), the spell (`Learn`), and the entry is not intact any more, for a tower on both planes. `Won`.

**Traps**

- `PartCount` counts `Spell_Or_Special > 0` and the specials on top of it.
- No book or retort was possible: one more item worth up to 1200 if there are fewer than 3, otherwise 1000 mana. This changes the lair.
- Amounts are `int16_t` and guard counts `uint8_t` in the old code. Use the same types while calculating where they can overflow (`budget`, `loot_budget`, `guard1_count`).
- The missing `break` in the race roll, item values passed as the item power, the spell of a tower, which for rarity 1 raises the budget instead of lowering it: all kept.
- `Generate` makes 102 entries: 6 towers on Arcanus, the same 6 on Myrror, 30 nodes, 25 strong and 32 weak lairs, 3 that are not intact. Each gets an ID, also the unused ones.
- `AddRuins` takes the first entry that is not intact, with a new ID.
- The bridge knows only what the human has found. Compare `ReadLairs()` after `WriteLairs()`, not the lairs of the module directly.

**Tests**

- Unit tests with fakes for `IUnits`, `IItems`, `ISpells`, `IBattles`, `IWizards` and `IPlayerDecisions`: declined, empty lair, lost with every way the survivors can come back, won with every kind of reward, no free hero slot, 9 units on the square, a tower on both planes, ruins with and without room, `Serialize` and damaged data.
- On real worlds, 3 seeds: `Generate` against the old functions, called again on a finished world (tried, it works); `Enter` for every lair against `Lair_Combat` for a computer player with 8 Great Drakes (wins) and with 4 Sprites (loses). Same lairs, wizards, items and state of the generator. `FOldGameBridgeTest.FightsAsTheOldCode` shows how.

**Done when** all of that passes with gcc and clang, without warnings, and the report says which old functions can go and who still uses `_LAIRS`.
