// What the program does when a screen is left. Screens never see the session, FGameInstance does the steps.

#ifndef GAME_NEXT_STEP_H
#define GAME_NEXT_STEP_H

#include <variant>

#include "GameSettings.h"

struct FNextScreen {};                          // which one is in current_screen
struct FMainMenu {};                            // the game is over
struct FStartGame { FGameSettings Settings; };
struct FLoadGame { int Slot; };                 // Continue, too
struct FQuitProgram {};

using FNextStep = std::variant<FNextScreen, FMainMenu, FStartGame, FLoadGame, FQuitProgram>;

// Runs the screen in current_screen, once.
FNextStep RunOldScreen();

#endif // GAME_NEXT_STEP_H
