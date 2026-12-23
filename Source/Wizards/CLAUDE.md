# Wizards

What belongs to a wizard: gold, mana, power and how it is split, casting skill, fame, retorts, books, known spells.

The whole picture is in [ARCHITECTURE.md](../../ARCHITECTURE.md). These are the rules for this module.

**Not started.** This folder has only the rules so far. Comes with step 7.

**May use:** The rules group. That is Defs, Core, GameApi and the `Public` headers of World, Pathfinding, Units, Towns, Wizards, Spells, Battle, Diplomacy and Session.

## Rules

- Every wizard is treated the same. Nothing here knows who is a person and who is an AI.
- No wizard has a fixed number for "the human".
- The bonuses of the original AI are applied in one marked, deprecated place.
- No drawing, no input, no waiting for anything except an answer from `IPlayerDecisions`.
- `Public` has interfaces, plain data and the function that creates the module. Classes are in `Private`.
- Data is private. It is saved and loaded with `Serialize(FArchive &)`, which works both ways.

## Comes from the old code

`_players`, `INITGAME`, parts of `NEXTTURN` and `CITYCALC`, `SCORE`.
