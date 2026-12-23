# World

The map: terrain, minerals, nodes, lairs, towers, roads, and what each wizard has explored.

The whole picture is in [ARCHITECTURE.md](../../ARCHITECTURE.md). These are the rules for this module.

**Not started.** This folder has only the rules so far. Comes with step 3.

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
