// The heroes of the module Units for old code, which knows them by player and unit type.
//
// They belong to the module, _HEROES2 is a window onto it, for reading. Everything that changes a hero goes through these functions.

#ifndef GAME_OLD_GAME_HEROES_H
#define GAME_OLD_GAME_HEROES_H

#include <cstdint>

namespace OldGameBridge
{

// For tests: the module and the window are the same.
bool AreHeroesInStep();

// A type, or ST_UNDEFINED. Class: 0 any, 1 no champion, 2 champion. Free of charge: anyone would come, otherwise it depends on the fame.
int16_t PickRandomHero(int Player, bool bIsFree, int Class);
int CountDeadHeroes(int Player);

// In service, or gone forever
void SetHeroGone(int Player, int UnitType);
// He may come back
void SetHeroLost(int Player, int UnitType, int Level, int Experience, const char * Name);
void LimitHeroLevel(int Player, int UnitType, int Limit);
// Only for the person: the name he gets when he comes back
void SetHeroName(int UnitType, const char * Name);

} // namespace OldGameBridge

#endif // GAME_OLD_GAME_HEROES_H
