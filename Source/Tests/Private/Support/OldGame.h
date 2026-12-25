// The old game without a window, for tests that play it.

#ifndef TESTS_OLD_GAME_H
#define TESTS_OLD_GAME_H

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

// What a person does in a window: a key, or a click when there is none.
struct FInput
{
    char Key = 0;
    int16_t X = 0;
    int16_t Y = 0;
};

// The old code has one game per program, in globals, so everything here is static.
class FOldGame
{
public:
    // Null when a test can start a game now.
    static const char * ReasonToSkip();

    // Creates a world from the seed, saves it and loads it again.
    static void StartNewWorld(uint32_t Seed);

    // Loads a save from the folder TestData, or from any folder when the name has a path.
    static void LoadSave(const std::string & FileName, uint32_t Seed);

    // Ends the turn of the human, who does nothing. Questions are answered with Esc.
    static void PlayTurn();

    // The turn of the towns, in which only the one in this slot works: all others trade, and nobody grows, starves or casts.
    static void GrowOneTown(int Slot);

    // Keeps the world, and brings it back, to run the old and the new code on the same one. Also the state of the generator.
    static void TakeSnapshot();
    static void RestoreSnapshot();

    // The turn, a few numbers per wizard, and a hash of every part of the save. No game data, so it can be kept in git.
    static std::string DescribeWorld();

    // Shows a screen of the old game, gives a hash of its 320x200 picture and palette after a few frames, and leaves it
    // with Esc, or by quitting the game for a screen that has no Esc.
    static uint64_t CaptureScreen(void (*ShowScreen)(), bool bLeaveByQuitting = false);

    // Runs old code that opens windows. As soon as a picture stands still, it is noted down and the next input is given, Esc after the last one.
    // Gives one line for every picture, with a hash of its pixels, without the palette, which can be in motion. For one that never
    // stands still it is the hash of all pictures in the movement.
    // With FramesPerInput it does not wait for that, but notes down the picture and gives the next input every so many frames. For
    // windows that always move, as the one of a city. What moves has to start the same each time.
    // The pictures go into the folder MAGIC_SAVE_PICTURES of the environment, if there is one.
    static std::string UseWindows(const std::function<void()> & Run, const std::vector<FInput> & Inputs, int FramesPerInput = 0);

    static void Shutdown();
};

// First line of every test that uses FOldGame.
#define SKIP_WITHOUT_OLD_GAME() \
    if(const char * Reason = FOldGame::ReasonToSkip()) { GTEST_SKIP() << Reason; }

#endif // TESTS_OLD_GAME_H
