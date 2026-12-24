# Wizards

What belongs to a wizard: gold, mana, power and how it is split, casting skill, fame, retorts, books, known spells.

The whole picture is in [ARCHITECTURE.md](../../ARCHITECTURE.md). These are the rules for this module.

**Finished and connected.** `FWizardSubsystem` owns gold, mana, power, skill, fame, books, retorts and spells of all wizards, and the game uses it. Creating the wizards of a new game (`INITGAME`) and the score come later, with Session.

`TakeOver()` and `Overwrite()` are only for the old code, see [Game](../Game/CLAUDE.md).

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

## Done

These functions are gone, old code calls `OldGameWizards.h` instead: `Player_Add_Gold`, `Player_Add_Mana`, `Player_Base_Casting_Skill`, `Casting_Cost_Reduction`, `Player_Spell_Research_Bonus`, `Players_Update_Magic_Power`, `Player_Magic_Power_Distribution`, `Player_Magic_Power_Income_Total`, `Update_Players_Gold_Reserve`, `Players_Apply_Magic_Power`. The module was compared with them on real worlds before that (commit `309adfab`, `WizardsAgainstOldCodeTest.cpp`).

**Still to do, with the modules they belong to:** old code writes the fields directly in many places. Each of them becomes a call of `IWizards` when its file is converted, and when a field has no user any more, it goes.

**Good to know**

- Three limits: income stops at 32,000 (`MAX_SINT2`), `AddGold` and `AddMana` at 30,000, and `LimitReserves` cuts to 30,000 at the end of the turn. `AddGold` does not stop at 0, income and upkeep do.
- The old values are `int16_t`, fame is `uint16_t`. Where a result could differ, it is calculated in the same type.
- The original bug that a banished wizard gets the income of the wizard before is in `OldGameBridge::ApplyMagicIncome()`, not in the module.
- `NodePercent` is the bonus of the original AI. `UpdatePower` does not know who is a computer player.
