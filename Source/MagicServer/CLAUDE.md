# MagicServer

The server program: lobby and many games at once, without a game window.

The whole picture is in [ARCHITECTURE.md](../../ARCHITECTURE.md). These are the rules for this module.

**Not started.** This folder has only the rules so far. Comes with step 13.

**May use:** Session, AI, Network, Core.

## Rules

- Each session on its own thread, sharing nothing.
- The host of a game decides its options, which slots are open and which AI plays the others.
- A player is known by name. A name is unique within a game, and a seat can be taken only while its player is not connected.
- When a player is gone, the game waits. The host may let an AI play until they return.
