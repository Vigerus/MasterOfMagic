# Network

Connection and messages between client and server.

The whole picture is in [ARCHITECTURE.md](../../ARCHITECTURE.md). These are the rules for this module.

**Not started.** This folder has only the rules so far. Comes with step 13.

**May use:** GameApi, Defs, Core. Protobuf only here.

## Rules

- Translates between Protobuf messages and the structs of GameApi. Decides nothing about the game.
- No Protobuf type in `Public`.
- Never blocks the UI. Data from the other side is never trusted: size, version and content are checked.
- `FRemotePlayer` is the `IPlayer` on the server for a person far away; the client has its counterpart, so the UI does not notice the difference.

## Comes from the old code

Nothing in this repository. From ReMoM's `multiplayer` branch: the message layer `MP_Net` and the test player `mp_bot.py`.
