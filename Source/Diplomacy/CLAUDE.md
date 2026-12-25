# Diplomacy

Relations between wizards, treaties, trades, declaring war.

The whole picture is in [ARCHITECTURE.md](../../ARCHITECTURE.md). These are the rules for this module.

**Skeleton.** The interface `IDiplomacy` is **provisional**: only what the first modules need, and it does nothing yet. It is completed before the work on this module starts (step 7).

**May use:** The rules group. That is Defs, Core, GameApi and the `Public` headers of World, Pathfinding, Units, Towns, Wizards, Spells, Battle, Diplomacy and Session.

## Rules

- Works between any two wizards: person and AI, two people, two AIs.
- An offer is a question to the other player. Between two people it is answered at the start of the other one's turn, so it is stored and saved here.
- Texts belong to the UI. An offer is data.
- No drawing, no input, no waiting for anything except an answer from `IPlayerDecisions`.
- `Public` has the class of the module and plain data. The `I...` that is there now has only one real implementation: do not extend it, it is up for removal (see the root `CLAUDE.md`).
- Data is private. It is saved and loaded with `Serialize(FArchive &)`, which works both ways.

## Comes from the old code

`DIPLOMAC` (rules).
