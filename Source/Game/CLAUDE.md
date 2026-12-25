# Game

The old code, taken over from ReMoM. It gets smaller with every step until it is gone.

The whole picture is in [ARCHITECTURE.md](../../ARCHITECTURE.md). These are the rules for this module.

**May use:** Everything.

## The bridge

`OldGameBridge` connects old and new while both live side by side, and is the only new code here:

- It reads and writes the globals as the data of the new modules (`ReadLairs()`, `WriteLairs()`), and fills the static data.
- It has the old functions behind the new interfaces (`CreateUnits()`, `CreateBattles()`), so a new module can run on a real world before the modules it needs are converted.
- `Connect()` gives it the one pointer to the session. `FGameInstance` calls it (`FOldGame` in the tests). It is the only one allowed, and only for old code.

**A connected module owns its data, and the old global is a window onto it.** So far these are `_players` with the module Wizards, `_LAIRS` with World, `_UNITS`, `_HEROES2`, `_ITEMS`, and the heroes and vaults in `_players` with Units, and `_CITIES`, `_city_queues`, `_FORTRESSES`, and `capital_race` in `_players` with Towns. For `_players`:

- The fields have the type `TOldWizardField` (Engine, `OldField.h`) and are used as before. Reading reads the window. Writing goes to the module at once.
- `OldGameBridge::GetWizards()` is the module. What is changed through it is in the window at once, too. Never change the module of the session past it while old code runs.
- After loading or starting a game, `TakeOverGame()` fills the modules from the globals.
- A pointer to a field needs `TOldWizardField<...> *`, or `AsArray()` for reading. Do not cast it, that goes past the module. Cast to `int` when a field goes to `printf` or `LOG_...`.
- `AreWizardsInStep()` checks both; the recorded games do it after every turn.
- `OldGamePathfinding.h` has the module Pathfinding for old code, which keeps paths in its own arrays.
- `OldGameWizards.h` has the rules of the module for old code that knows players by their index, and what a wizard gets and pays per turn (`GetIncome()`, `GetManaUpkeep()`).

`_LAIRS` is `const`, because hardly anything writes it: changes go through `OldGameLairs.h`. `End_Of_Combat()` writes the surviving guards into `_LAIRS_writable`, and the module takes them from there at the end of the battle. `AreLairsInStep()` checks both.

`_HEROES2` is `const` in the same way: changes go through `OldGameHeroes.h`, `AreHeroesInStep()` checks both. Only creating a new game (`Init_Heroes`) and loading write it directly, before `TakeOverGame()`. The names of lost heroes (`hero_names_table`) are written by the same functions.

`_ITEMS` is `const`, and the vaults have a type that can only be read (`TOldReadOnlyField`): changes go through `OldGameItems.h`, `AreItemsInStep()` checks all of it. Slots are used again, IDs never, so the bridge keeps a table of which item is in which slot (`ToItemId()`, `ToItemSlot()`). Loading numbers them anew. The slots from 132 on are drafts that old code writes with `_ITEMS_writable`; `AddItem()` makes an item of one.

`_UNITS` and `_players[].Heroes` can be written as before, as the wizards: their fields are `TOldUnitField` and `TOldUnitText`, and every write tells the module about the whole unit. The functions are in `OldGameUnits.h`, `AreUnitsInStep()` checks both:

- The bridge keeps a table of which `FUnitId` is in which slot (`ToUnitId()`, `ToUnitSlot()`). A unit keeps its ID when the slots move. Loading numbers them anew.
- A dead unit is gone from the module at once. Its slot stays, with owner and plane -1 and no ID, until `Delete_Dead_Units()`. A slot that gets an owner and a plane again is a new unit. Zombies and undead are not: `End_Of_Combat()` changes them before `KillUnit()`, so they keep their ID.
- In a battle: what is on plane 9 (summoned) is not in the module. A unit with owner 100 (recalled) stays in it as it was, and the module hears of its changes when the owner is set again.
- `_units` is read-only. `AddUnitSlot()` makes a unit of the slot behind the last one, which can be filled freely before. `DropLastUnitSlot()` and `RemoveUnitSlot()` take units away.
- After writing past the fields (`memcpy`, `fread`, `Refresh()`, `_units_writable`) call `TakeOverGame()`.

`_CITIES`, `_city_queues`, `_FORTRESSES` and `_players[].capital_race` can be written as before, too: every write tells Towns about the whole town, or the whole capital (`OnOldTownChanged()`). What a town earns and where it comes from, its rebels, needed farmers, largest size and growth, what it can produce and what that costs, its queue, buying and selling, its turn, and what is forgotten at the end of a turn come from the module (`OldGameTowns.h`), the other rules still from the old functions. `AreTownsInStep()` checks both:

- Their fields are `TOldTownField` and `TOldTownText`. The padding and `road_connections`, which belongs to World, stay raw. A field tells nothing when the value is there already, because the old code writes towns millions of times.
- The slots are in the order of the module. The bridge keeps a table of which `FCityId` is in which slot (`ToTownId()`). A town keeps its ID when the slots move. Loading numbers them anew.
- `UpdateTown()`, `CountRebels()` and the others need a slot that is a town already. Two of them correct the farmers, as the original did when it was only asked.
- The production window edits a copy of the queue (`s_CITY_QUEUE`) with `AddToQueue()` and the others. `SetQueue()` gives it to the town. An outpost, which the module refuses, takes it as before.
- `Buy()` and `Sell()` also do what the module refuses and the original did: a computer player without enough gold, a town of somebody else after a late message, building status 3. `sold_building` is neither yes nor no in a new world until the first turn is over, so `CanSell()` does not look at it.
- At the end of the turn, `ForgetRemovedBuildings()` keeps two things of the original: a building with status 3 stays as it is, and so does what it has replaced, and only the towns of the current player may sell again. In all others `sold_building` stays, also when it is neither yes nor no.
- `GrowTowns()` is the turn of all towns. It writes one town into its slot before old code looks at it: for its enchantments, for the Grand Vizier, and when it disappears, because the slot behind the last town is in the save. It keeps of the original: building status 3 when a removed building is finished (written with the report), the Population Boom that stays with its slot, and at most 20 messages of each kind. An enchantment can destroy a town, too (Chaos Rift an outpost).
- The slots of a new unit are counted with the dead ones, and it keeps `Rd_From_X` and `Rd_From_Y` of the unit before (`FLinkedUnits::Create`).
- **After every change through the module call `RefreshTowns()`**, before old code runs on: it writes back the towns and capitals that differ, closes the slots of towns that are gone, and adds new ones. Roads, messages and `Reset_City_Area_Bitfields()` are up to the caller.
- The module does not know building status 3 (it reads as removed), other values of `sold_building` than yes and no, contacts of players that do not exist, products behind the end of the queue, and bytes behind the end of the name. They stay in the slot.
- The Grand Vizier is turned on and off with `SetGrandVizier()`, which tells the module who leads. `TakeOverGame()` sets the leaders, the bonuses and the settings of the session.
- A name is filled in a local text first, then `Set()`. A bit in `contacts` is set in a copy, which is then written back.
- `_cities` is read-only. `AddTownSlot()` makes a town of the slot behind the last one, which can be filled freely before. `RemoveTownSlot()` takes one away, with its queue.
- Only loading and starting a game write past the fields and to `_cities_writable`, and `TakeOverGame()` follows. In tests, `WriteTowns()` leaves the module in step.

`OldGameBridge::CreateSession()` gives the session the modules that are still old code (`FOldModules` in Session), so a connected module can use them. When another module is connected, it goes out of there.

The windows of a person are in `OldGameLairs.cpp`: `FPersonAtTheScreen` answers `IPlayerDecisions`, `ShowEvent()` shows events at once.

## Rules

- **One agent at a time changes this module**, as far as its task says (ARCHITECTURE.md, part 9). The architect reviews and merges.
- **No new code here.** New features and new classes go to their own module.
- A fix may be made here, in place, following the root `CLAUDE.md`.
- A file is not cleaned up for its own sake, only when it is converted.
- No new globals, and no new use of `HUMAN_PLAYER_IDX`.
- Before converting something, read the recipe in `ARCHITECTURE.md`, part 9.
