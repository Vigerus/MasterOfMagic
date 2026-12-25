# Session

One running game. Creates and owns all rules modules, runs the turns, checks actions, builds views, sends events, saves and loads.

The whole picture is in [ARCHITECTURE.md](../../ARCHITECTURE.md). These are the rules for this module.

**Started:** `FSession` creates and owns all rules modules in the order of their dependencies, the random numbers, the ID counter and the stream of events, and saves and loads them. No game is played with it yet: turns, actions and views come with step 8.

`FOldModules` are modules the old code still plays, which the session gives to its other modules instead of its own.

The getters in `ISession` are for connecting the old code, and so is `SetSettings()`: the old code creates the session before a game is chosen. They go when it plays through actions and views.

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
- `Public` has the class of the module and plain data. The `I...` that is there now has only one real implementation: do not extend it, it is up for removal (see the root `CLAUDE.md`).
- Data is private. It is saved and loaded with `Serialize(FArchive &)`, which works both ways.

## Comes from the old code

`NEXTTURN`, `EVENTS`, `LOADSAVE`, `CONQUEST` (rules), `INITGAME`.
