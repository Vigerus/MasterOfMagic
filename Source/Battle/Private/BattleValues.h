#ifndef BATTLE_BATTLE_VALUES_H
#define BATTLE_BATTLE_VALUES_H

#include <cstddef>

#include "BattleTables.h"

// What the units of a battle can do. Units are given by their index in FBattleState::Units.
namespace BattleValues
{

// A unit as it is without a battle: also for its window, for prices of mercenaries, and for spells on the map
FBattleUnit MakeUnit(const FBattleUnitSource & Source, const FBattleWorld & World, const FBattleTables & Tables);
// The Leadership and so on of both sides, and light and darkness of the town and the world. At the start of the battle and of every turn, before UpdateUnit().
void UpdateSides(FBattleState & State);
// After everything that changes a unit. Not the moves left.
void UpdateUnit(FBattleState & State, size_t Unit, const FBattleTables & Tables);
int GetMoves(const FBattleState & State, size_t Unit, const FBattleTables & Tables);        // per turn, in half points

} // namespace BattleValues

#endif // BATTLE_BATTLE_VALUES_H
