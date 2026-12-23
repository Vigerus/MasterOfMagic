#ifndef GAMEAPI_GAME_SETTINGS_H
#define GAMEAPI_GAME_SETTINGS_H

#include "Archive.h"

// Chosen when a game is created, the same for the whole game.
struct FGameSettings
{
    int Difficulty = 0;     // god_, how strong monsters, lairs and events are
    int MagicPower = 0;     // gom_
    int LandSize = 0;       // gol_

    void Serialize(FArchive & Archive) { Archive << Difficulty << MagicPower << LandSize; }
};

#endif // GAMEAPI_GAME_SETTINGS_H
