# Game

The old code, taken over from ReMoM. It gets smaller with every step until it is gone.

The whole picture is in [ARCHITECTURE.md](../../ARCHITECTURE.md). These are the rules for this module.

**May use:** Everything.

## Rules

- **Only the architect changes this module** while the new modules are being built.
- **No new code here.** New features and new classes go to their own module.
- A fix may be made here, in place, following the root `CLAUDE.md`.
- A file is not cleaned up for its own sake, only when it is converted.
- No new globals, and no new use of `HUMAN_PLAYER_IDX`.
- Before converting something, read the recipe in `ARCHITECTURE.md`, part 9.
