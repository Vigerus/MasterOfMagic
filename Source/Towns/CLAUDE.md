# Towns

Towns and outposts: buildings, production and its queue, population, food, unrest, town enchantments.

The whole picture is in [ARCHITECTURE.md](../../ARCHITECTURE.md). These are the rules for this module.

**State:** connected: the module of the session owns the towns, the capitals and who leads them. `_CITIES`, `_city_queues`, `_FORTRESSES` and `capital_race` are windows onto it ([Game](../Game/CLAUDE.md)). What a town earns and where it comes from, its rebels, needed farmers, largest size and growth, what it can produce and what that costs, its queue, buying and selling, and what is forgotten at the end of a turn come from here; the old code asks through `OldGameTowns.h`. The other rules still come from the old functions in the table below, which are replaced next (`PLAN.md`). The interface is `ITowns`, `ITownMap` (the land, passed in) and `TownData.h` in GameApi.

**May use:** The rules group. That is Defs, Core, GameApi and the `Public` headers of World, Pathfinding, Units, Towns, Wizards, Spells, Battle, Diplomacy and Session.

## Rules

- What a town earns is calculated in one place, `CalculateWork()`. The windows with the details (`GetDetails`, `TownDetails.cpp`) have a calculation of their own, because the original shows other numbers than the town earns, and its bugs stay as long as the game must not change. Do not make one from the other. Only small parts that are the same in both are in `TownParts.h`.
- A town has an `FCityId` that never changes. A destroyed town is gone at once.
- What it needs from World and Spells, which come later in the order, is passed in: `FTownInput`.
- Does not know who is a person. `SetLeader` says who decides about the products of a wizard (a person, a person with the Grand Vizier, a computer player), `SetBonus` who has the bonuses of the original AI. Nothing is guessed from a queue. Independent towns are always led by the computer.
- `Adopt`, `Forget`, `Overwrite` and `TakeOver` are only for the bridge. They take everything and check nothing: between two writes of the old code a town can be strange.
- `KnownBy` is sorted, as the bits of the old code.
- The settings belong to the session, and it changes them when a game is loaded. Do not keep a copy.
- Never removes a unit. `Grow` says through `FTownTurnCalls::HasNoRoom` who has to go, and the caller finds a square for it, because only World knows the land.
- `Grow` leaves more to its caller, at the moment it happens: `ChooseProduct` when the Grand Vizier leads a town that is `Undecided` at the end of its production, `AfterTown` for its enchantments, and `TownIsGone` directly after a town or outpost has disappeared, with its last data, for roads and messages.
- `ForgetRemovedBuildings` changes only buildings, `AllowSelling` only whether the towns of one wizard may sell again. Neither looks at a queue: a person is told first that something can not be produced any more, and whoever tells him calls `DropImpossibleProducts`.
- `ITownMap` gives what a square is worth before it is shared, for food and for production. The module halves it.
- `CalculateOutput` and `GetPopulationGrowth` are the only place where their parts are added up.
- No drawing, no input, no waiting for anything except an answer from `IPlayerDecisions`.
- `Public` has interfaces, plain data and the function that creates the module. Classes are in `Private`.
- Data is private. It is saved and loaded with `Serialize(FArchive &)`, which works both ways.

## Comes from the old code

`CITYCALC`, `CityQueue`, `RACETYPE`, `Outpost` (rules), `City_ovr55` (rules), `AIBUILD` stays with the AI.

Not here: drawing the town (`CITYSCAP`), its windows, what a computer player builds (`AIBUILD`), what town enchantments do at the end of a turn (Spells), roads and the map (World), conquering (Session).

## Task

`FTownSubsystem`, all of `ITowns.h`.
**Working on it:** write only in `Source/Towns/Private` and `Source/Tests/Private/Towns`. Something is missing in `Public`, GameApi, CMake or the bridge? Ask the architect, do not work around it. How to compare with the old code is in [Tests](../Tests/CLAUDE.md), fakes start from `Support/EmptyModules.h` and are in a namespace of their own (`TownFakes`). Bugs of the original are kept, noted in one short comment `// Original bug: ...`, and reported.

**Replaces**

| New | Old |
|---|---|
| `CalculateOutput` | done. What is left is only for the surveyor (`Compute_Base_Values_For_Map_Square`): `Terrain.cpp`: `City_Road_Trade_Bonus`, `Square_Gold_Income`, `Square_Magic_Power` |
| `GetDetails` | done |
| `GetRebels` | done |
| `GetMaximumPopulation`, `GetMinimumFarmers`, `GetPopulationGrowth` | done. What is left is only for outposts: `CITYCALC.cpp`: `City_Food_Terrain` |
| which squares, and which are shared | `CITYCALC.cpp`: `Get_Useable_City_Area`, `Reset_City_Area_Bitfields`, `City_Area_Square_Is_Shared` |
| `GetTotals`, `GetEnchantmentUpkeep` | done. Old code asks through `OldGameWizards.h`: `GetIncome()`, `GetManaUpkeep()`, `GetTownEnchantmentUpkeep()` |
| `CanProduce`, `HasLandFor` | done. `ProdScr.cpp`: `Calculate_Product_Array`, the list for computer players, stays old: it counts building status 3 as there, which the module does not know. The same for `Building_Allows_List` and `City_Race_Can_Unlock_Building`, what the production window shows under "Allows" |
| `GetCost`, `GetCostToBuy` | done. What is left is only for the surveyor: `Terrain.cpp`: `Square_Unit_Cost_Reduction` |
| `Buy` | done |
| `CanSell`, `Sell` | done |
| `RemoveBuilding` | `City_ovr55.cpp`: `City_Remove_Building`, for damage by spells and battles, and for what the module refuses to sell |
| `SetQueue`, `SynchronizeQueue`, `DropImpossibleProducts`, and `TownQueue.h`, with which a person edits a copy | done (new, not from the original). What is left is only for the turn: `CityQueue.cpp`: `City_Queue_Next`, `City_Queue_Skip` |
| `Found` | `City_ovr55.cpp`: `Init_Outpost`; `Outpost.cpp`: `Create_Outpost`, only the rules for the town. The name stays empty, the caller sets it |
| `Destroy`, `SetOwner`, `Damage` | `City_ovr55.cpp`: `Destroy_City`, `Change_City_Ownership`, `Apply_Damage_To_City`, `City_Check_Production`, `City_Cancel_Production`, without wizards, roads and exploring |
| `GrowOutposts` | `CITYCALC.cpp`: `All_Outpost_Population_Growth` |
| `Grow` | `NEXTTURN.cpp`: `Apply_City_Changes`, `City_Apply_Production`, without the enchantments, volcanoes and `Player_Colony_Autobuild_HP`; the town in `FinishUnit` and `TakeSettlersFromTown`; `Terrain.cpp`: `City_Best_Weapon` |
| `ForgetRemovedBuildings`, `AllowSelling` | done |

**Traps**

- The old values are bytes. Production, food, power and research wrap around after 255, gold is cut at 255 before the bonus. The bonus is applied to the byte, and the result is a byte again.
- The order inside `CalculateOutput` matters: gold uses the production that is already in the town (`construction` is Trade Goods), before the bonus and from the calculation just before.
- The original corrects the farmers when it counts the rebels: too many farmers and rebels together make **all** citizens farmers, less than 0 become 0. Asking the module changes nothing. Who corrects them: `Update` in the module, and for the old code, which relies on it, the bridge: `CountRebels()` always, `GetPopulationGrowth()` only when the answer says so (`FTownGrowth::Farmers`: Housing, more than 1 citizen, and nothing that ends the calculation before). `CalculateOutput` gives the same numbers as `Update`, without changing the town.
- `GreatWasting` and `Armageddon` of others set the calm to -1 or -2 and throw away what was counted before; what comes after still counts. Oracle and Animists' Guild calm only when built, not when replaced. The garrison is counted only when it is needed, on the plane of the town, without fantastic units.
- For an independent town the original reads player 5 (`tax_rate`, `capital_race`). Both are 0 there, so it is unrest under Barbarians without taxes. `ReadCapitals()` has no entry for it.
- `ReadCapitals()` has an entry for every wizard, also when his fortress is gone: the race of his capital still counts for unrest, and the town at that place is still the capital. Nothing in the module may depend on `FCapital::bHasFortress`.
- Shared squares: the old code marks only squares inside of the map, so across the left and right edge nothing is shared, although the squares belong to both towns. It looks at all towns, of all owners, also outposts. Halving is done per square, after all bonuses for it.
- Minerals are compared with the whole special for gold, power and weapons, and with the low four bits for unit costs and outposts. A square with a mineral and wild game or nightshade at once gives no gold in the old code. `FTownSquare` has all three.
- A Miners' Guild doubles the savings by iron and coal instead of 50 % more. The limit of 50 % is only for units that get savings at all; ships, casters of Fireball or Doom Bolt (`SpellAbilities`), and purifiers get none.
- `GetPopulationGrowth`: nothing at exactly the maximum, also when the town starves. Growth over 100 is lost. At 25 nothing shrinks. Independent towns stop at `(Difficulty + 1) * 2`, but `Grow` cuts at 8.
- `GrowOutposts`: the terrain special is read from the square with the number of the **town**, not of the loop, and from town 25 on from memory (`Stack_Garbage_Range`). Keep it for the first 25; for the others take the square of the loop and leave them out of the comparison. The bonus for outposts is `OutpostGrowth` of the difficulty for everyone, also for a person: 100, 100, 150, 200, 400 percent.
- `Grow` goes through the towns by index while `Destroy_City` closes the gap, so the town after a deserted outpost is skipped, and the code goes on with the wrong one at once ("should `continue`"). The same for settlers who empty a town. Keep the order of the random numbers; find out what really happens and write it down here.
- A town that shrinks keeps its number of farmers, and its size is not limited to 5 there. Counting the rebels may later make everybody a farmer.
- A building finished while `Removed` becomes 3 in the old code, which means nothing to anyone. Here it stays `Removed`; `CanProduce` allows it, as the old code does. The old code never forgets a 3, so the bridge hides it from `ForgetRemovedBuildings`.
- `Pestilence` rolls for every town that has it, also with 1 citizen: `Population > Random(10)`.
- A unit: `Create` first, then, as with `Evict_Weakest_Unit`, at most one unit has to go for each new one: `HasNoRoom`, at once, before `AfterTown` and the next town. Not when no unit was created. When the caller does nothing, the square stays too full. `Create` gets `bIsFromTown`, `Weapons` from Alchemists' Guild, mithril and adamantium, `Experience` for level 1 (Fighters' Guild), 2 (War College) or 3 (Altar of Battle). The message about a lost unit belongs to the caller.
- Settlers take 1 population. The last people of a fortress stay: the test in the old code only runs for independent towns, so it never helps. Without people the town is destroyed, also a capital.
- `TooManyUnits`: the old code tests `_units + 1 < 1000`, while no unit is created with more than 980 (950 for a computer player). In between the product is lost without a message. `_units` also counts the units that died in this turn, so `Grow` asks `IUnits::GetCount()`.
- A person's town takes the next product from the queue. With the Grand Vizier it gets `Undecided` when nothing real is left in the queue, but not when damage has emptied it, as in the old code. A town of a person without a queue gets one from its product, also with the vizier. A computer player gets `Undecided` after every product; one that has given a queue, at its end, or when the product lost its buildings: then the queue is empty.
- A computer player has no units above 950, a person above 980, also with the Grand Vizier.
- `DropImpossibleProducts` always cleans the queue, whoever leads. `Sell` does that only for a person, a computer player becomes `Undecided`.
- Settlers who empty a town: the old code goes on with the next one, which can be a town of a person without a queue. Then `City_Queue_Next` finds an empty queue, and the town gets a product from memory. The Grand Vizier looks at that next town, too.
- Selling: one building per turn, for a third of its cost, city walls for a sixth, at least 1.

**Tests**

- Unit tests with fakes for every method, every building, enchantment and race that has a rule, and `Serialize` with damaged data.
- On real worlds, 3 seeds, 60 turns, before every turn: the module filled from `ReadTowns()` and `ReadCapitals()` against each old function in the table, for every town. The same again with rare things set in the old data: enchantments, buildings, population from 1 to 25, all tax rates, events, retorts, corruption, two towns next to each other, also across the edge.
- `GrowOutposts` and `Grow` with the same random numbers: afterwards the same towns, units and state of the generator. Without the enchantments of the old code in between: turn off Consecration, Stream of Life, Chaos Rift, Gaia's Blessing and Nightshade for that.
- Deliberate mistakes: change at least 30 places in a copy, one after the other; a test must find each.

**Done when** all of that passes with gcc and clang, without warnings, and the report says which old functions can go and who still uses them, who writes the fields of `_CITIES` directly (a list per field and file), and which bugs were found.
