# AI

Computer players. Any number of independent implementations of `IAiPlayer`.

The whole picture is in [ARCHITECTURE.md](../../ARCHITECTURE.md). These are the rules for this module.

**Not started.** This folder has only the rules so far. Comes with step 11.

**May use:** GameApi, Defs, Core.

## Rules

- An AI gets a view and submits actions, like a person. No access to the rules modules.
- Levels are different AIs. No bonuses, no extra knowledge.
- Follows the personality and objective it is given.
- Remembers by itself what it has seen, and saves that with its own `Serialize`.
- Implementations share nothing except helpers that work on a view.
- Random decisions use a generator of its own, saved with it.
- A standard battle AI is used for auto battles and for the chance to win.
- **The original AI** is in a folder of its own. Only it may use the deprecated methods that show everything.

## Comes from the old code

`AIBUILD`, `AIDATA`, `AIDUDES`, `AIMOVE`, `AISPELL`, `CMBTAI`.
