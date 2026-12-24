// The part of OldGameBridge that the program needs to create a session.

#ifndef GAME_OLD_GAME_DATA_H
#define GAME_OLD_GAME_DATA_H

#include <cstdint>
#include <memory>

#include "GameSettings.h"
#include "StaticData.h"

class ISession;

namespace OldGameBridge
{

// A session whose modules can use those that are still old code.
std::unique_ptr<ISession> CreateSession(const FStaticData & Data, const FGameSettings & Settings, uint32_t Seed);

// The session the old code plays with, or none. The only pointer to it, and only for the old code.
void Connect(ISession * InSession);

// The old code has just loaded or started a game: the modules get their data from the globals.
void TakeOverGame();

// Init_Engine() must have run. The resources are not needed. The program and the tests use MakeStaticData().
FStaticData MakeStaticData();
FUnitTypeTable MakeUnitTypeTable();
FHeroTypeTable MakeHeroTypeTable();
FSpellTable MakeSpellTable();
FItemTables MakeItemTables();
FTownTables MakeTownTables();

FGameSettings ReadSettings();

} // namespace OldGameBridge

#endif // GAME_OLD_GAME_DATA_H
