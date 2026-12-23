# Pathfinding

Finds paths: on the world map and in battle.

The whole picture is in [ARCHITECTURE.md](../../ARCHITECTURE.md). These are the rules for this module.

**Interfaces complete:** `IMapPathfinder` and `IBattlePathfinder`. The classes are skeletons that find nothing.

**May use:** The rules group. That is Defs, Core, GameApi and the `Public` headers of World, Pathfinding, Units, Towns, Wizards, Spells, Battle, Diplomacy and Session.

## Rules

- Knows no units. It gets a grid with costs and gives back a path.
- One finder for the map, one for battle, behind the same kind of interface. Special movement (flying, sailing) is a different cost, not a special case in the finder.
- No state between two calls.
- No drawing, no input, no waiting for anything except an answer from `IPlayerDecisions`.
- `Public` has interfaces, plain data and the function that creates the module. Classes are in `Private`.
- Has nothing to save.

## Comes from the old code

`MovePath`, `CMBTMVPT`, the movement cost maps.

## Task

`FMapPathfinder` and `FBattlePathfinder`.
**Working on it:** write only in `Source/Pathfinding/Private` and `Source/Tests/Private/Pathfinding`. Something is missing in `Public`, GameApi, CMake or the bridge? Ask the architect, do not work around it. How to compare with the old code is in [Tests](../Tests/CLAUDE.md). Bugs of the original are kept, noted in one short comment `// Original bug: ...`, and reported.

**Replaces**

| New | Old |
|---|---|
| `CombineMoveCosts` | `UnitMove.cpp`: `Init_MovePathMap` |
| `FindPath`, `FindReachable` on the map | `MovePath.cpp`: `Move_Path_Find`; the back-trace in `Make_Move_Path` (`UnitMove.cpp`) and in the three users in `WZD_o143.cpp` |
| `FindPathNearby` | `Make_Move_Path` for a computer player, with `Move_Path_Search_Box`, without the cache `_ai_move_path_table` |
| `IBattlePathfinder::FindPath` | `CMBTMVPT.cpp`: `Combat_Move_Path_Find` |
| `IBattlePathfinder::FindReachable` | `CMBTMVPT.cpp`: `Combat_Move_Path_Valid` |

Not part of it: marking occupied squares (`Update_MovePathMap`), the cost maps themselves and roads (later World), the cache of the computer players, `Find_Shortest_Path` in `MAPGEN.cpp` (only for rivers, goes with the map generator).

**Many paths have the same cost, and the player sees which one is taken.** So the order of the search counts, not only the result: keep the passes, the order of the neighbours and `<` instead of `<=`.

**Traps, map**

- A pass goes down from the row of the start, then up from it, and repeats until nothing changes. **It ends at a row without any passable square**, so what is behind such a row is found only from the other side or not at all.
- Rows 0 and 39 are never entered, unless the start is there.
- Total costs are `uint8_t` and wrap around after 255.
- With the start in row 0 or 39 the old code reads outside of the array. The new one treats rows outside of the map as unreachable; leave these starts out of the comparison and report it.
- `FindPathNearby`: outside of the box is impassable. No path in the box: search everywhere, with the original costs. A box near the bottom goes over the edge.
- `CombineMoveCosts`: flying first (2 everywhere, 0 on roads), then sailing, then forester together with mountaineer, then the rest. Read `Copy_Memory_Less_Than` for what happens with impassable squares.

**Traps, battle**

- One pass direction, rows 0 to 19 only. The search repeats only when a square got another predecessor, not when it only got cheaper.
- `FindPath` adds 1 for diagonal steps, `FindReachable` does not.
- A square outside of the field, or an impassable target: empty.
- The old search overwrites the start of the cost map with its path, and callers search again on the damaged map. The new finder does not touch the costs. Report which callers depend on it, the architect decides when connecting.
- Will run thousands of times per second in simulated battles: no allocation except the result.

**Tests**

- Unit tests: straight, around an obstacle, over the left and right edge of the map, no path, target impassable, start equal to target, each trap above.
- Against the old functions: every combination of abilities on both planes of 3 generated worlds, with 2,000 random pairs of squares each, `FindPath` and `FindPathNearby`; 5,000 random battlefields with 10 to 60 % impassable squares. The whole path must be the same, not only its cost. The old battle functions need `_cmbt_movepath_cost_map`, `_cmbt_mvpth_c`, `_cmbt_mvpth_x`, `_cmbt_mvpth_y` and `_cmbt_path_data`: point them to buffers of the test.
- The time of 10,000 battle searches, printed by the test, old and new.

**Done when** all of that passes with gcc and clang, without warnings, and the report says which old functions can go.
