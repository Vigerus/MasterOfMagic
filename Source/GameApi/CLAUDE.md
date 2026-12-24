# GameApi

Everything the outside may know about the game. AI, GameUI and Network see nothing else.

The whole picture is in [ARCHITECTURE.md](../../ARCHITECTURE.md). These are the rules for this module.

**Started:** IDs, positions, settings, static data, the first questions, events, actions and results. `FPlayerView`, `IBattlePlayer`, `FBattleSetup`, `FBattleResult` and `IAiPlayer` come with their steps.

**May use:** Defs, Core.

## Rules

- Only interfaces and plain structs. No logic.
- `FPlayerView`: what one player may see now. Contains copies, never references into the rules.
- Actions (`FMoveUnits`), results with a reason, events, questions (`IPlayerDecisions`), `IBattlePlayer`, `FBattleSetup`, `FBattleResult`, `IAiPlayer`.
- IDs (`FUnitId`, `FCityId`, `FLairId`) are 32-bit numbers in types of their own. 0 is "none". No `FWizardId` as the owner means monsters or an independent town.
- All events go into one stream, `FGameEvents`, so their order is kept. A new event is a struct with everything needed to show it, added at the end of `FGameEvent`.
- Static data (`FStaticData`: unit types, heroes, spells, items) has only the fields the new code uses. Add one when it is needed, and fill it in `OldGameBridge`.
- A new question is a new method in `IPlayerDecisions`, so UI, AI and Network must all answer it before it compiles.
- Before adding something, ask: may a player know this? If not, it does not belong here.
- Methods that show everything exist only for the original AI and are `[[deprecated]]`.
