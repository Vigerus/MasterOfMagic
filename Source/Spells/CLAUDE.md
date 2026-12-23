# Spells

Research, casting on the map, what spells do outside battle, overland enchantments.

The whole picture is in [ARCHITECTURE.md](../../ARCHITECTURE.md). These are the rules for this module.

**Skeleton.** The interface `ISpells` is **provisional**: only what the first modules need, and it does nothing yet. It is completed before the work on this module starts (step 7).

**May use:** The rules group. That is Defs, Core, GameApi and the `Public` headers of World, Pathfinding, Units, Towns, Wizards, Spells, Battle, Diplomacy and Session.

## Rules

- A spell changes other modules only through their interfaces.
- Choosing a target is a question to the player or part of the action, never a click inside the spell.
- An animation is an event.
- No drawing, no input, no waiting for anything except an answer from `IPlayerDecisions`.
- `Public` has interfaces, plain data and the function that creates the module. Classes are in `Private`.
- Data is private. It is saved and loaded with `Serialize(FArchive &)`, which works both ways.

## Comes from the old code

`OverSpel`, `Spells128`, `Spells129`, `Spells130`, `Spells132`, `SPLMASTR` (rules), `Spellbook` (rules). Animations go to GameUI: `Spells133`, `Spells137`.
