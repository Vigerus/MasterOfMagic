# Tests

All automatic tests, with GoogleTest.

The whole picture is in [ARCHITECTURE.md](../../ARCHITECTURE.md). These are the rules for this module.

**Not started.** This folder has only the rules so far. Comes with step 1.

**May use:** Everything.

**Comes from the old code:** `Integrity_Check`.

## Rules

- Every converted subsystem is tested here in the same step.
- GoogleTest is in `F:\progs\libs`, with its path in a props file, as for SDL3.
- Each module has its own folder here, written by whoever works on that module.
- A test needs no window, no sound and no waiting.
- Recorded games: save, seed and number of turns, and the world that must come out.
- Tests that need the original game files are skipped when `Original` is empty.
- A fixed bug gets a test that fails without the fix.
