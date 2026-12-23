# Battle

A battle from `FBattleSetup` to `FBattleResult`.

The whole picture is in [ARCHITECTURE.md](../../ARCHITECTURE.md). These are the rules for this module.

**Skeleton.** The interface `IBattles` is **provisional**: only what the first modules need, and it does nothing yet. It is completed before the work on this module starts (step 10).

**May use:** The rules group. That is Defs, Core, GameApi and the `Public` headers of World, Pathfinding, Units, Towns, Wizards, Spells, Battle, Diplomacy and Session.

## Rules

- **Runs without a UI and changes nothing outside itself.** The session applies the result.
- Everything it needs is in the setup. It never asks another module about the current world.
- Same setup and same seed, same result.
- Each side is an `IBattlePlayer`.
- Can run thousands of times: no file access, no waiting, as little allocating as possible.
- One set of rules. No separate formula for quick battles.
- The setup for a chance to win is built from a player's view, never from the real world.
- No drawing, no input, no waiting for anything except an answer from `IPlayerDecisions`.
- `Public` has interfaces, plain data and the function that creates the module. Classes are in `Private`.
- Data is private. It is saved and loaded with `Serialize(FArchive &)`, which works both ways.

## Comes from the old code

`Combat` (rules), `COMBINIT`, `CMBMAGIC` (rules), combat parts of `Spells131` and `Spells133`. `CMBTAI` goes to AI.
