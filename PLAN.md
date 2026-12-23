# Magic: plan and status

For picking the work up again, also in a new Claude session. Last update: 2026-12-23. Rules for the code are in [CLAUDE.md](CLAUDE.md), building is in [README.md](README.md).

## Goal

Turn the ReMoM fork into a modern C++ game in its own repository. Matching the original program exactly is no longer a goal: original bugs get fixed.

1. Split the code into smaller modules by feature: World, AI, Pathfinding, Towns/Buildings, Fights.
2. Modern C++: CamelCase, classes, `enum class`, containers, no loose global variables.
3. A network layer for multiplayer, once the structure allows it. ReMoM has a first version on its `multiplayer` branch (dedicated server, client joins from the main menu, Next Turn waits for all players, then the server runs the AI).
4. An interface for the AI, so there can be different ones. An AI must not know everything: limited information about resources, enemy positions and army strength.
5. Graphics stay as they are, no high-res versions. Upscaling must be pixel-perfect.
6. Clean up code marked `/* CLAUDE */` and `/* HACK */`, and remove unimportant comments.
7. One place for defines, enums and file names.

## Decisions

- Magic has its own settings and saves. Original and ReMoM saves are not supported.
- The player's original game goes to `Original` (ignored by git), Magic's own LBX files are in `Data`.
- SDL3 only, C++20, CRLF line endings, 4 spaces.
- Tests and helper tools from ReMoM are not here yet; they come over step by step.
- No layouts, renames or fixes that change how the game plays without asking first.
- Łukasz pushes to GitHub himself. Work is delivered as local commits on `main`, one per change.

## Done

**Project:** own repository, solution generated in the root folder, all code as `.cpp`, dead files removed, modules laid out as in Unreal (`Source/<Module>/Public` and `Private`): Defs, Core (was STU), Platform, Engine (was MoX), Game (was MoM), Magic (the program).

**Shared defines:** collected in `Source/Defs/Public` (`WorldDefs.h`, `TownDefs.h`, `UnitDefs.h` and so on).

**Enums:** each has its own header there, with a `ToIndex()` for array indexes. The fields that hold the values are still plain integers.

| Enum | Header |
|---|---|
| `UnitType` | `UnitTypes.h` |
| `Race` | `Races.h` |
| `Building` | `Buildings.h` |
| `Spell` | `Spells.h` |
| `OverlandEnchantment` | `OverlandEnchantments.h` |
| `CityEnchantment` | `CityEnchantments.h` |
| `Retort` | `Retorts.h` |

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

**Enums are paused** (2026-12-23). Łukasz wants to work on something else first and will say what.

When enums continue, the magic realms are next, with one open question: they exist in two orders, `sbr_` (Nature, Sorcery, Chaos, Life, Death; about 700 uses) and `mr_` (Chaos, Death, Life, Nature, Sorcery; about 110 uses), and the data files and saves use both. The suggestion is one `Realm` enum in the `sbr_` order, with one function that converts from the other. Not decided.

**Suggested order for the modules:**

1. Core and Engine must stop including Game headers. See the TODO in their `CMakeLists.txt`.
2. Pathfinding, the easiest to separate: a world pathfinder and a battle pathfinder.
3. World.
4. Units and Towns.
5. AI, behind the interface from the goals.
6. Battle and Magic.
7. The turn itself, then the network layer.

**Smaller things:**

- `Defs/FileNames.h` for the LBX names, which are spread over the code.
- Move the ReMoM test program (`DeMoM`) here as a `Tests` project. Already useful from outside the repository, see below.
- About 1470 comments marked `OGBUG` describe original bugs. Each is a candidate for a fix.

**Known bugs, not fixed:**

- `Combat.cpp`, setting up the battlefield: clears 30 city enchantments, the array has 26.
- `DIPLOMAC.cpp`, `Change_Relations`: the war roll for the Spell of Mastery tests `Spell::EarthLore`.
- `AISPELL.cpp`: `have_the_chosen` tests for Barbarian Spearmen, not The Chosen.
- `AISPELL.cpp`: `target_spell_scores` is `int8_t`, so scores of 200 and 250 turn negative.
- `Combat.cpp`: a hero in battle unit slot 19 is not offered its own spells by the AI.

**Not checked in the game yet:** all changes after `1ab8fa02` have only been compiled on Linux. The last Windows build seen is from 2026-12-23 20:22. Nobody has listened to the scream or looked at the troll houses.

## How changes are checked

- **A change that must not alter anything** (renames, enums): build before and after with the same options on Linux and compare the `.o` files. They must be identical, or every difference explained. `-fmacro-prefix-map` keeps paths out of them.
- **Data tables:** compare with the player's own LBX files, the original bytes noted in comments, or the [wiki](https://masterofmagic.fandom.com/wiki/List_of_Heroes).
- **A change in behaviour:** ReMoM's `src/DeMoM.c` and `src/Game_Save_Dump.c` compile against Magic's libraries after small edits (include names, renamed identifiers). Its `--ai-dead-units` mode loads `assets/SAVECMBT.GAM` and runs an AI turn; adding calls there runs any function on a real game. The usual check is 40 AI turns from 3 random seeds, before and after.
