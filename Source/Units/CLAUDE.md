# Units

Units, heroes, items.

The whole picture is in [ARCHITECTURE.md](../../ARCHITECTURE.md). These are the rules for this module.

**Skeleton.** The interface `IUnits` and `IItems` is **provisional**: only what the first modules need, and it does nothing yet. It is completed before the work on this module starts (step 7).

**May use:** The rules group. That is Defs, Core, GameApi and the `Public` headers of World, Pathfinding, Units, Towns, Wizards, Spells, Battle, Diplomacy and Session.

## Rules

- A unit has an `FUnitId` that never changes and is never used again. The counter is saved.
- There is no stack object. A stack is the units on one square.
- A dead unit is removed at once and its ID is no longer found. No half-dead units with owner -1.
- Values of a unit after all bonuses are calculated in one place.
- No drawing, no input, no waiting for anything except an answer from `IPlayerDecisions`.
- `Public` has interfaces, plain data and the function that creates the module. Classes are in `Private`.
- Data is private. It is saved and loaded with `Serialize(FArchive &)`, which works both ways.

## Comes from the old code

`UNITTYPE`, `UnitMove`, `Items`, `ItemMake` (rules), `WZD_o059`, `WZD_o108`, `WZD_o146`, `UNITSTK` (rules), `HIRE` (rules), `SETTLE`, parts of `CITYCALC` and `Spells132`.
