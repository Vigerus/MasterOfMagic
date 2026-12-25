# Tests

All automatic tests, with GoogleTest.

The whole picture is in [ARCHITECTURE.md](../../ARCHITECTURE.md). These are the rules for this module.

**Running them:** `ctest -C Debug` in the build folder, or `RUN_TESTS` in Visual Studio. Each test gets a process of its own. `bin/Debug/Tests` runs them all in one process, but then only the first one that plays the old game, the rest is skipped.

**Where they run:** with gcc and clang on Linux, with AddressSanitizer (gcc) for every task, and with Visual Studio after every merge into `modules`. There, an error that the debug runtime finds makes the test fail.

**Starting:** `Startup()` in `Support/OldGame.cpp` does the same as `FGameInstance`, in the same order: `Init_Engine()`, static data, session, and only then the resources. Keep it that way, or the tests hide mistakes of the program.

| Folder | What is in it |
|---|---|
| `Private/Support` | `FOldGame` plays the old game without a window: new world from a seed, load a save, play a turn, capture a screen. `CheckExpectedText` compares with a file in `Expected` |
| | `FOldBattle` is an old battle without its screen, to compare the rules of `Battle` |
| `Private/RecordedGames` | 3 seeds, 60 turns each, a hash of every part of the save every 10 turns |
| `Private/Screens` | main, armies, cities, magic and city screen: a hash of the picture and the palette |
| `Private/<Module>` | the tests of that module |

**When a result changes on purpose:** run once with `MAGIC_UPDATE_EXPECTED=1` in the environment, check the diff of `Expected`, and explain it in the commit. The files have hashes and a few numbers only, never game data.

**May use:** Everything.

**Comes from the old code:** `Integrity_Check`.

## Comparing with the old code

1. `FOldGame::StartNewWorld(Seed)`, and some `PlayTurn()` for a richer world.
2. `FOldGame::TakeSnapshot()`, run the old function, keep its result (`OldGameBridge::ReadLairs()` and so on) and `Get_Random_Seed()`.
3. `FOldGame::RestoreSnapshot()`, create the new module with the interfaces from `OldGameBridge` and `OldGameBridge::CreateRandom()`, run it, write its data back.
4. The data and the state of the generator must be the same. If they are not, the log in `bin/Debug/TestData` helps: with `_cmd_line_seed` set, every random call of the old code is in it.

`Bridge/OldGameBridgeTest.cpp` has an example. Old functions that open windows need a person: `FOldGame::UseWindows()` gives them keys and clicks and notes down every picture (`World/LairWindowsTest.cpp`). `random.h` turns `Random(...)` into a macro, so do not call a variable `Random` in a test that includes it.

## Recording windows

`FOldGame::UseWindows()` waits until a picture stands still. The window of a town never does, so give it a number of frames as the third parameter: it notes down the picture and gives the next input every so many frames. 16 are enough, with 8 a question is not there yet after a click. `Towns/TownWindowsTest.cpp` has examples.

- What moves has to start the same each time: animations, the pointer, the palette from which shadows are mixed. See `ResetScreen()` there.
- When turns follow, load the snapshot with `LoadSave()`. `RestoreSnapshot()` leaves the state of the computer players as it is.
- With a folder in `MAGIC_SAVE_PICTURES` in the environment, every picture is written there as a BMP file. Look at them: a click that has hit nothing gives a picture, too. Never commit them.
- Check the effect as well (gold, queue, buildings), not only the pictures.

The expected files `TownWindows*.txt` come from the old code, before Towns was connected. When such a test fails, the new code is wrong: do not write them again.

## Rules

- Every converted subsystem is tested here in the same step.
- GoogleTest is in `F:\progs\libs`, with its path in a props file, as for SDL3.
- A test that uses `FOldGame` starts with `SKIP_WITHOUT_OLD_GAME()` and plays one game only.
- Fakes in a header are in a namespace of their own (`LairFakes`). Two classes with the same name in two tests make the program do anything.
- Each module has its own folder here, written by whoever works on that module.
- A test needs no window, no sound and no waiting.
- Recorded games: save, seed and number of turns, and the world that must come out.
- Tests that need the original game files are skipped when `Original` is empty.
- A fixed bug gets a test that fails without the fix.
