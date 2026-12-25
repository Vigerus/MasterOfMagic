# Pathfinding

Finds paths: on the world map and in battle.

The whole picture is in [ARCHITECTURE.md](../../ARCHITECTURE.md). These are the rules for this module.

**Finished and connected.** `FMapPathfinder` and `FBattlePathfinder` find all paths of the game. Old code uses them through `OldGamePathfinding.h` in Game.

**May use:** The rules group. That is Defs, Core, GameApi and the `Public` headers of World, Pathfinding, Units, Towns, Wizards, Spells, Battle, Diplomacy and Session.

## Rules

- Knows no units. It gets a grid with costs and gives back a path.
- One finder for the map, one for battle, behind the same kind of interface. Special movement (flying, sailing) is a different cost, not a special case in the finder.
- No state between two calls.
- No drawing, no input, no waiting for anything except an answer from `IPlayerDecisions`.
- `Public` has the class of the module and plain data. The `I...` that is there now has only one real implementation: do not extend it, it is up for removal (see the root `CLAUDE.md`).
- Has nothing to save.

## Comes from the old code

`MovePath`, `CMBTMVPT`, the movement cost maps.

## Done

These are gone: `MovePath.cpp`, `CMBTMVPT`, `Init_MovePathMap`, `Move_Path_Search_Box`, `Copy_Memory_Less_Than` and `movepath_cost_map`. The module was compared with them on real worlds before that (commits `b8843364` and `de7bbc1f`, `MapPathfinderOldCodeTest.cpp` and `BattlePathfinderOldCodeTest.cpp`), and again in the running game while it was connected: 40 turns from 3 seeds and 64 battles.

**Not part of it:** marking occupied squares (`Update_MovePathMap`), the cost maps themselves and roads (later World), the cache of the computer players (`_ai_move_path_table`, later AI), `Find_Shortest_Path` in `MAPGEN.cpp` (only for rivers, goes with the map generator).

**Good to know**

- **Many paths have the same cost, and the player sees which one is taken.** So the order of the search counts, not only the result: keep the passes, the order of the neighbours and `<` instead of `<=`.
- Map: a pass goes down from the row of the start, then up from it, and repeats until nothing changes. Rows 0 and 39 are never entered, unless the start is there. When the row of the start has no passable square, not even the start itself, nothing is found.
- Total costs are `uint8_t` and wrap around after 255. Then a way can lead in a circle: the old code never came back from there, the new one finds no path.
- Battle: rows 20 and 21 are never entered. The search repeats only when a square got another predecessor, not when it only got cheaper. `FindPath` adds 1 for diagonal steps, `FindReachable` does not.
- Two original bugs are in the bridge, not in the module: `CombineMoveCosts()` damages the map for swimmers, and `FindBattlePath()` leaves its path in the costs, because `Do_Auto_Unit_Turn()` (`CMBTAI.cpp`) searches again on them. They go with the callers.
- `_cmbt_mvpth_c` has only the costs of the path now, all other squares have 255. The old code reads others only by mistake (`Auto_Move_Unit_Step_Cost(-1)`).
- Will run thousands of times per second in simulated battles: no allocation except the result.
