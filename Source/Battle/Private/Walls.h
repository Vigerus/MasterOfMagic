#ifndef BATTLE_WALLS_H
#define BATTLE_WALLS_H

#include "BattleState.h"

class IRandom;
struct FBattleTables;

bool HasIntactWall(const FBattleField & Field, FBattleSquare Square);
void BreakWall(FBattleField & Field, FBattleSquare Square);

// Units of the attacker with Wall Crusher, and only an intact wall
bool CanCrushWall(const FBattleState & State, const FBattleUnit & Unit, FBattleSquare Square);

// Burns a unit outside of the town whose target is inside, and gives the damage. It may die.
FDamage RollWallOfFire(const FBattleField & Field, FBattleUnit & Unit, const FBattleTables & Tables, IRandom & Random);

#endif // BATTLE_WALLS_H
