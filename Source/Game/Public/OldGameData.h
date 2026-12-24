// The part of OldGameBridge that the program needs to create a session.

#ifndef GAME_OLD_GAME_DATA_H
#define GAME_OLD_GAME_DATA_H

#include "GameSettings.h"
#include "StaticData.h"

class ISession;

namespace OldGameBridge
{

// The session the old code plays with, or none. The only pointer to it, and only for the old code.
void Connect(ISession * InSession);

// The old code has just loaded or started a game: the modules get their data from the globals.
void TakeOverGame();

// The LBX files must be loaded.
FUnitTypeTable MakeUnitTypeTable();
FHeroTypeTable MakeHeroTypeTable();
FSpellTable MakeSpellTable();
FItemTables MakeItemTables();

FGameSettings ReadSettings();

} // namespace OldGameBridge

#endif // GAME_OLD_GAME_DATA_H
