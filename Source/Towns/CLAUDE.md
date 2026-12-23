# Towns

Towns and outposts: buildings, production and its queue, population, food, unrest, town enchantments.

The whole picture is in [ARCHITECTURE.md](../../ARCHITECTURE.md). These are the rules for this module.

**Skeleton.** The interface `ITowns` is **provisional**: only what the first modules need, and it does nothing yet. It is completed before the work on this module starts (step 7).

**May use:** The rules group. That is Defs, Core, GameApi and the `Public` headers of World, Pathfinding, Units, Towns, Wizards, Spells, Battle, Diplomacy and Session.

## Rules

- What a town earns is calculated in one place, and the breakdown shown to the player comes from the same calculation.
- A town has an `FCityId`.
- No drawing, no input, no waiting for anything except an answer from `IPlayerDecisions`.
- `Public` has interfaces, plain data and the function that creates the module. Classes are in `Private`.
- Data is private. It is saved and loaded with `Serialize(FArchive &)`, which works both ways.

## Comes from the old code

`CITYCALC`, `CityQueue`, `RACETYPE`, `Outpost` (rules), `City_ovr55` (rules), `AIBUILD` stays with the AI.
