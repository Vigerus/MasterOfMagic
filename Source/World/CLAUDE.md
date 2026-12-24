# World

The map: terrain, minerals, nodes, lairs, towers, roads, and what each wizard has explored.

The whole picture is in [ARCHITECTURE.md](../../ARCHITECTURE.md). These are the rules for this module.

**First part finished and connected: lairs.** `FLairSubsystem` owns them, and the game uses it. Nodes, terrain, towers, roads, exploration and the monsters from `AIDATA` get interfaces of their own later.

**May use:** The rules group. That is Defs, Core, GameApi and the `Public` headers of World, Pathfinding, Units, Towns, Wizards, Spells, Battle, Diplomacy and Session.

## Rules

- Each feature is a subsystem of its own: `FLairSubsystem`, `FNodeSubsystem`, ...
- Exploration is stored per wizard.
- Other modules ask by position or ID and never see the arrays.
- No drawing, no input, no waiting for anything except an answer from `IPlayerDecisions`.
- `Public` has interfaces, plain data and the function that creates the module. Classes are in `Private`.
- Data is private. It is saved and loaded with `Serialize(FArchive &)`, which works both ways.

## Comes from the old code

`Lair`, `Terrain`, `Roads`, `MAPGEN`, `WZD_o143`, `Explore`, the monsters and raiders in `AIDATA`.

`TakeOver()` is only for the old code, see [Game](../Game/CLAUDE.md).

## Done: lairs

These functions are gone, old code calls `OldGameLairs.h` instead: `Square_Has_Lair`, `Lair_Combat`, `Lair_Generate_Treasure`, `EZ_SpecialTreasure`, `Lair_Magic_Realm`, `Lair_Loot_Gold_And_Mana`, `Lair_Clear`, `Create_Lair`, `Set_Upper_Lair_Guardian_Count` and the last part of `Rampage_Combat_City`. The module was compared with them on real worlds before that (commit `310ed215`, `OldLairsTest.cpp`): 45 generated worlds, 891 battles, 900 rewards. The way of a person is compared picture by picture (`LairWindowsTest.cpp`).

**`Enter`, in this order** (it decides the random numbers):

1. Ask `EnterLair`. Without guards the answer is ignored. Then the wizard is in `FoundBy`, also after a no, and `FLairFound` is sent, on every visit.
2. If there are guards: `FightMonsters`, then the wizard is in `FoughtBy`. Only the first kind decides whether there are any, as in the original.
3. The survivors go back into the lair, one after the other: first kind, second kind, otherwise it becomes the second kind if that one had nobody before the battle, otherwise it is lost. An empty first kind takes over the second one. After a victory both counts are 0.
4. Won: roll the reward, `FLairCleared`, gold and mana, the prisoner, `FItemsFound`, the spell. Then the entry is not intact any more, for a tower on both planes.

**Good to know**

- The number and the order of the entries are those of the original, 102, because random picks depend on them. `FLairId` is not the index: ruins get a new ID in an old entry.
- `FLairFound` and `FLairCleared` tell more than other players may know. The session has to filter them.
- Guards of ordinary unit types fight as undead (`Lair_Make_Guardians`). `FMonsterGroup` does not say so yet; Battle needs it.
- `PartCount` counts books and retorts twice, because the message of the original depends on it.

**Still to do, with the modules they belong to:** old code reads `_LAIRS` in `AIDATA`, `AIDUDES`, `AIMOVE`, `MAPGEN`, `MainScr`, `MainScr_Maps`, `Outpost`, `Surveyor`, `AdvsrScr`, `Combat`, `ALLOC`, `MOM_SCR`, `LOADSAVE` and the debug tools in Core. `Lair_Combat_Do`, `Lair_Make_Guardians` and the lair blocks of `End_Of_Combat` go with Battle, the windows in `Lair.cpp` with GameUI.
