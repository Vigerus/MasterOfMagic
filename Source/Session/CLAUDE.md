# Session

One running game. Creates and owns all rules modules, runs the turns, checks actions, builds views, sends events, saves and loads.

The whole picture is in [ARCHITECTURE.md](../../ARCHITECTURE.md). These are the rules for this module.

**Not started.** This folder has only the rules so far. Comes with step 2.

**May use:** The rules group. That is Defs, Core, GameApi and the `Public` headers of World, Pathfinding, Units, Towns, Wizards, Spells, Battle, Diplomacy and Session.

## Rules

- The only place that knows all rules modules.
- Players take turns one by one, in every mode.
- Every action is checked here, whoever sent it.
- `FPlayerView` is built here and contains only what that player may see.
- Knows players as `IPlayer`. It cannot tell a person from an AI or a remote player.
- No global state: several sessions can run in one program, each on its own thread.
- Saving: a header, then one block per subsystem through its `Serialize`.
- No drawing, no input, no waiting for anything except an answer from `IPlayerDecisions`.
- `Public` has interfaces, plain data and the function that creates the module. Classes are in `Private`.
- Data is private. It is saved and loaded with `Serialize(FArchive &)`, which works both ways.

## Comes from the old code

`NEXTTURN`, `EVENTS`, `LOADSAVE`, `CONQUEST` (rules), `INITGAME`.
