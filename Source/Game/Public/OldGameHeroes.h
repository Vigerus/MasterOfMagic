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

// The first one, ST_UNDEFINED when there is none
int16_t FindFreeHeroSlot(int Player);
// They come to the fortress and take the first free slot. Afterwards the hero is the unit in the slot _units - 1.
// A hired hero is still free, because he can be sent away: the caller calls SetHeroGone() when he stays.
void HireHero(int Player, int UnitType);
void ResurrectHero(int Player, int UnitType);

// In service, or gone forever
void SetHeroGone(int Player, int UnitType);
// He may come back
void SetHeroLost(int Player, int UnitType, int Level, int Experience, const char * Name);
void LimitHeroLevel(int Player, int UnitType, int Limit);
// Only for the person: the name he gets when he comes back
void SetHeroName(int UnitType, const char * Name);

} // namespace OldGameBridge

#endif // GAME_OLD_GAME_HEROES_H
