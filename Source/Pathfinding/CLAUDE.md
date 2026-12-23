# Pathfinding

Finds paths: on the world map and in battle.

The whole picture is in [ARCHITECTURE.md](../../ARCHITECTURE.md). These are the rules for this module.

**Not started.** This folder has only the rules so far. Comes with step 7.

**May use:** The rules group. That is Defs, Core, GameApi and the `Public` headers of World, Pathfinding, Units, Towns, Wizards, Spells, Battle, Diplomacy and Session.

## Rules

- Knows no units. It gets a grid with costs and gives back a path.
- One finder for the map, one for battle, behind the same kind of interface. Special movement (flying, sailing) is a different cost, not a special case in the finder.
- No state between two calls.
- No drawing, no input, no waiting for anything except an answer from `IPlayerDecisions`.
- `Public` has interfaces, plain data and the function that creates the module. Classes are in `Private`.
- Data is private. It is saved and loaded with `Serialize(FArchive &)`, which works both ways.

## Comes from the old code

`MovePath`, `CMBTMVPT`, the movement cost maps.
