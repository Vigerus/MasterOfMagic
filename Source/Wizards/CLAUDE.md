# Wizards

What belongs to a wizard: gold, mana, power and how it is split, casting skill, fame, retorts, books, known spells.

The whole picture is in [ARCHITECTURE.md](../../ARCHITECTURE.md). These are the rules for this module.

**Interface complete** for the data and the turn: `IWizards`. `FWizardSubsystem` is a skeleton that only keeps, saves and loads. Creating the wizards of a new game (`INITGAME`) and the score come later, with Session.

**May use:** The rules group. That is Defs, Core, GameApi and the `Public` headers of World, Pathfinding, Units, Towns, Wizards, Spells, Battle, Diplomacy and Session.

## Rules

- **Depends on no other rules module**, so that every other one can depend on it. What it needs from towns, units, spells and events it gets as numbers.
- Every wizard is treated the same. Nothing here knows who is a person and who is an AI.
- No wizard has a fixed number for "the human".
- The bonuses of the original AI are applied in one marked, deprecated place.
- No drawing, no input, no waiting for anything except an answer from `IPlayerDecisions`.
- `Public` has interfaces, plain data and the function that creates the module. Classes are in `Private`.
- Data is private. It is saved and loaded with `Serialize(FArchive &)`, which works both ways.

## Comes from the old code

`_players`, `INITGAME`, parts of `NEXTTURN` and `CITYCALC`, `SCORE`.

Not here, although they are in `_players`: heroes and items (Units), relations (Diplomacy), research, casting and overland enchantments (Spells), plans of the computer players (AI), the history (Session).

## Task

`FWizardSubsystem`, all of `IWizards.h`.
**Working on it:** write only in `Source/Wizards/Private` and `Source/Tests/Private/Wizards`. Something is missing in `Public`, GameApi, CMake or the bridge? Ask the architect, do not work around it. How to compare with the old code is in [Tests](../Tests/CLAUDE.md). Bugs of the original are kept, noted in one short comment `// Original bug: ...`, and reported.

**Replaces**

| New | Old |
|---|---|
| `AddGold`, `AddMana` | `City_ovr55.cpp`: `Player_Add_Gold`, `Player_Add_Mana` |
| `GetCastingSkill`, `UpdateNominalSkill` | `NEXTTURN.cpp`: `Player_Base_Casting_Skill` |
| `GetCastingCostReduction` | `NEXTTURN.cpp`: `Casting_Cost_Reduction` |
| `GetResearchBonus` | `CITYCALC.cpp`: `Player_Spell_Research_Bonus` |
| `UpdatePower` | `CITYCALC.cpp`: `Players_Update_Magic_Power` |
| `GetMagicIncome` | `CITYCALC.cpp`: `Player_Magic_Power_Distribution`, `Player_Magic_Power_Income_Total` |
| `ApplyMagicIncome` | `NEXTTURN.cpp`: `Players_Apply_Magic_Power`, mana and skill |
| `GetGoldIncome`, `ApplyGoldIncome` | `NEXTTURN.cpp`: `Update_Players_Gold_Reserve` |
| `PayUpkeep` | `NEXTTURN.cpp`: the two subtractions in `Players_Apply_Upkeeps` |
| `LimitReserves` | `NEXTTURN.cpp`: the loop after `_turn++` in `Next_Turn_Calc` |
| `ExchangeGoldForMana`, `ExchangeManaForGold` | `MagicScr.cpp`: the OK button in `Alchemy_Popup` |

Not part of it: disbanding units and dropping enchantments when a person cannot pay (`WIZ_Match...`, belongs to Units and Spells), casting (`All_Players_Apply_Spell_Casting`), research, `Player_Fame` (needs heroes).

**Traps**

- Three limits: income stops at 32,000 (`MAX_SINT2`), `AddGold` and `AddMana` at 30,000, and `LimitReserves` cuts to 30,000 at the end of the turn. `AddGold` does not stop at 0 (a negative amount can go below), income and upkeep do.
- The old values are `int16_t`, fame is `uint16_t`. Where a result could differ, calculate in the same type.
- `UpdatePower`: mana short leaves everyone at 0, volcanoes included. A warped node costs 5. The conjunctions are applied one after the other, chaos, sorcery, nature, each with integer halving. Then the masteries. `NodePercent` is applied to the sum of the nodes, before towns and volcanoes. Not below 0 at the end. A banished wizard has 0. Nodes without an owner give nothing.
- `NodePercent` is the bonus of the original AI: one place, marked as deprecated in a comment. `UpdatePower` does not know who is a computer player.
- `GetMagicIncome`: research is what mana and skill leave after rounding, but with a research share of 0 it goes to skill, or to mana if skill is 0, too. Mana Focusing comes before the research of towns and heroes is added.
- In `Players_Apply_Magic_Power` a banished wizard gets the income of the wizard before (the variables are not reset). That is up to the caller; report it, do not build it in.
- `_players[].researching_spell_idx` can be negative (a new spell has to be chosen): then the old code reads in front of the spell table. Leave these wizards out of the comparison.
- `SetPowerShares`: each 0 to 100, together at most 100 (the original AI uses less). `SetTaxRate`: 0 to 6. Exchange: not more than there is, not negative; half is lost without Alchemy.

**Tests**

- Unit tests for every method, with the limits above, all retorts, and `Serialize` with damaged data.
- On real worlds, 3 seeds, 60 turns, before every turn: the module filled from `ReadWizards()` against each old function in the table, with the input from `ReadPowerInput()`, `ReadGoldIncomeInput()`, `ReadMagicIncomeInput()`. IDs fit when the wizards are added in order to a new `FIdGenerator`. Events (mana short, conjunctions), warped nodes and retorts are rare: set them in the old data for some of the turns.

**Done when** all of that passes with gcc and clang, without warnings, and the report says which old functions can go, and who changes these fields of `_players` directly (a list per field and file).
