// Starting and loading a game, without the screens where a person chooses it.

#ifndef GAME_OLD_GAME_START_H
#define GAME_OLD_GAME_START_H

#include <cstdint>

#include "GameDefs.h"

struct FGameSettings;

namespace OldGameBridge
{

constexpr int ContinueSlot = 8;         // the save that Continue loads, SAVE9.GAM

// Errors of LoadGame()
constexpr int16_t SaveNotUsable = 1;    // missing, or not from this version

// The wizards of the people are not in the settings: they are read from _players, _person_races and NEWG_Clicked_Race.
// Saves the new game to ContinueSlot.
void StartNewGame(const FGameSettings & Settings);

// Slot 0 is SAVE1.GAM. Returns MOM_NO_ERROR or an error. After an error the running game is as it was.
int16_t LoadGame(int Slot);

// After LoadGame(): the map comes next. With several people, the one whose turn it is takes the seat first.
void EnterLoadedGame();

} // namespace OldGameBridge

#endif // GAME_OLD_GAME_START_H
