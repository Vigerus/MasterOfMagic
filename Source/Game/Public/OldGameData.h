// The part of OldGameBridge that the program needs to create a session.

#ifndef GAME_OLD_GAME_DATA_H
#define GAME_OLD_GAME_DATA_H

#include "GameSettings.h"
#include "StaticData.h"

namespace OldGameBridge
{

// The LBX files must be loaded.
FUnitTypeTable MakeUnitTypeTable();
FHeroTypeTable MakeHeroTypeTable();
FSpellTable MakeSpellTable();
FItemTables MakeItemTables();

FGameSettings ReadSettings();

} // namespace OldGameBridge

#endif // GAME_OLD_GAME_DATA_H
