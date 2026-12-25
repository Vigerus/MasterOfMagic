// The units of the module Units for old code, which knows them by their slot in _UNITS.
//
// They belong to the module. _UNITS, and the heroes in _players, are windows onto it: whatever the old code writes into a slot goes to the module at
// once (see OldField.h). Two things differ on purpose:
// - A dead unit is gone from the module at once. Its slot stays, with the owner -1, until Delete_Dead_Units() closes the gap.
// - What only lives in a battle (on plane 9) is not in the module, and a unit that a battle marks as recalled (owner 100) keeps its owner there.

#ifndef GAME_OLD_GAME_UNITS_H
#define GAME_OLD_GAME_UNITS_H

#include <cstdint>
#include <optional>

#include "GameIds.h"
#include "IUnits.h"
#include "OverlandEnchantmentSet.h"
#include "UnitTypes.h"

namespace OldGameBridge
{

// For tests: the module and the window are the same.
bool AreUnitsInStep();

// The slot after the last one is filled: from now on it is a unit.
void AddUnitSlot();
void DropLastUnitSlot();
// Closes the gap. The slots behind it move, the units keep their IDs.
void RemoveUnitSlot(int Slot);

// New units go behind the last one, so afterwards the unit is in the slot _units - 1. False: there are too many, and nothing has changed.
// Dead units count until Delete_Dead_Units(), and a computer player stops earlier than the person.
bool HasRoomForUnit(int Player);
bool CreateUnit(EUnitType Type, int Player, int X, int Y, int Plane, int Experience = 0);
// For lairs and battles. On plane 9 it only lives in the battle and is not in the module.
bool CreateUnitWithoutLimit(EUnitType Type, int Player, int X, int Y, int Plane);
// With all that a town gives it. The limit is its own, for all slots. None: there are too many.
std::optional<FUnitId> CreateUnit(const FNewUnit & NewUnit, const FOverlandEnchantmentSet & Enchantments);

// The unit leaves the module at once, its slot stays until Delete_Dead_Units(). A hero loses his gear. Nothing happens to a dead one.
void KillUnit(int Slot, EUnitLoss Loss);
// The slot of the one who has to leave the square of this unit, -1 when there is room. A recalled one counts, too.
int16_t FindWeakestOfTooMany(int Slot);
int16_t FindWeakestOfTooMany(int X, int Y, int Plane);

// Also for slots that are not in the module: summoned in a battle, dead, or the one behind the last unit
int16_t GetUnitGoldUpkeep(int Slot);
int16_t GetUnitManaUpkeep(int Slot);
int16_t GetUnitMoves(int Slot);             // per turn, in half points
int16_t GetUnitMaxHits(int Slot);           // per figure

// A stack is a list of such slots, in any order.
void GetStackMoveFlags(const int16_t * Slots, int Count, int16_t * Flags);      // six flags, MM_CAVALRY to MM_FLYING. Cavalry is always 0.
int16_t GetStackMovesLeft(const int16_t * Slots, int Count);                    // in half points, 0 without units
int16_t FindBoatRiders(const int16_t * Slots, int Count, int16_t * Riders);     // the slots of those that need a ship. Gives their number.

// Experience, enchantments and level of the slot, also for one that is not in the module
void UpdateUnitLevel(int Slot);
// Wings, armor or fire breath at random, the same way
void ApplyChaosChannels(int Slot);

// The parts of a turn. Training and healing need a world without dead or recalled units.
void TrainUnits();                          // opens a window for every hero of the person who reaches a level
void HealUnits();
void RefreshUnitMoves();

// None also when the player has not enough gold, or a computer player does not want them. Charismatic is in the cost already.
std::optional<FMercenaryOffer> RollMercenaries(int Player);

int16_t GetFame(int Player);                // negative after a big loss. The neutral player has none.
int16_t GetArmyGoldUpkeep(int Player);      // without what fame pays, at least 0
int16_t GetArmyGoldUpkeepBeforeFame(int Player);
int16_t GetArmyManaUpkeep(int Player);      // only the units
int16_t GetArmyFoodUpkeep(int Player);

} // namespace OldGameBridge

#endif // GAME_OLD_GAME_UNITS_H
