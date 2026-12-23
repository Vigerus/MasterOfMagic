# GameApi

Everything the outside may know about the game. AI, GameUI and Network see nothing else.

The whole picture is in [ARCHITECTURE.md](../../ARCHITECTURE.md). These are the rules for this module.

**Not started.** This folder has only the rules so far. Comes with step 2.

**May use:** Defs, Core.

## Rules

- Only interfaces and plain structs. No logic.
- `FPlayerView`: what one player may see now. Contains copies, never references into the rules.
- Actions (`FMoveUnits`), results with a reason, events, questions (`IPlayerDecisions`), `IBattlePlayer`, `FBattleSetup`, `FBattleResult`, `IAiPlayer`.
- IDs (`FUnitId`, `FCityId`, `FLairId`) are 32-bit numbers in types of their own.
- A new question is a new method in `IPlayerDecisions`, so UI, AI and Network must all answer it before it compiles.
- Before adding something, ask: may a player know this? If not, it does not belong here.
- Methods that show everything exist only for the original AI and are `[[deprecated]]`.
