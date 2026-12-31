#ifndef GAMEAPI_GAME_SETTINGS_H
#define GAMEAPI_GAME_SETTINGS_H

#include "Archive.h"

// Chosen when a game is created, the same for the whole game.
struct FGameSettings
{
    int Difficulty = 1;     // god_, how strong monsters, lairs and events are
    int MagicPower = 1;     // gom_
    int LandSize = 1;       // gol_
    int PlayerCount = 1;    // all wizards, without the neutral player
    int HumanCount = 1;     // the first ones of them

    void Serialize(FArchive & Archive) { Archive << Difficulty << MagicPower << LandSize << PlayerCount << HumanCount; }
};

#endif // GAMEAPI_GAME_SETTINGS_H
