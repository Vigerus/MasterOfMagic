# Game

The old code, taken over from ReMoM. It gets smaller with every step until it is gone.

The whole picture is in [ARCHITECTURE.md](../../ARCHITECTURE.md). These are the rules for this module.

**May use:** Everything.

## The bridge

`OldGameBridge` connects old and new while both live side by side, and is the only new code here:

- It reads and writes the globals as the data of the new modules (`ReadLairs()`, `WriteLairs()`), and fills the static data.
- It has the old functions behind the new interfaces (`CreateUnits()`, `CreateBattles()`), so a new module can run on a real world before the modules it needs are converted.
- When a module is connected, the old code reaches it through the bridge, and the old global becomes a window onto it that the bridge fills. For that the bridge will need one pointer to the session, set by `FGameInstance`. It is the only one allowed, and only for old functions.

## Rules

- **Only the architect changes this module** while the new modules are being built.
- **No new code here.** New features and new classes go to their own module.
- A fix may be made here, in place, following the root `CLAUDE.md`.
- A file is not cleaned up for its own sake, only when it is converted.
- No new globals, and no new use of `HUMAN_PLAYER_IDX`.
- Before converting something, read the recipe in `ARCHITECTURE.md`, part 9.
