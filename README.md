# Magic

A modern C++ remake of Master of Magic (Simtex, 1994).

It started from [ReMoM](https://github.com/jbalcomb/ReMoM) by Jim Balcomb, a reconstruction of the original game program, and keeps its history. ReMoM aims to match the original exactly; Magic changes the architecture and adds features.

## Build

1. Install Visual Studio 2022 or 2026 with the C++ workload and its CMake tools.
2. Unpack SDL3 (`SDL3-devel-<version>-VC.zip`) to `libs` next to the repository, or set its folder in `props/SDL3.props`.
3. Copy your original Master of Magic 1.31, with all its files, to `Original`. Git ignores them.
4. Run `GenerateSolution.bat`, open `Magic.sln` (2022) or `Magic.slnx` (2026) and press F5.

The game is built to `bin\Debug` or `bin\Release`. `Magic.ini` next to it says where `Original` (`original_dir`) and `Data` (`data_dir`, Magic's own files) are; new copies come from `config\Magic.ini`.

The tests are optional: unpack the source of GoogleTest and set its folder in `props/GoogleTest.props`, then build and run the project `RUN_TESTS`. Without it the game is built without tests.

## Source

The code is in `Source`, one folder per module, laid out as in Unreal: `Public` has the headers other modules can include, `Private` has the rest.

| Module | What it is |
|---|---|
| Magic | the program |
| Game | rules, computer players, screens |
| Engine | drawing, fonts, sound, LBX files |
| Platform | window, input, video and audio on SDL3 |
| Core | logging, crash reports, ini files |
| Defs | shared defines and enums, headers only |
| GameApi | what the outside knows about the game: IDs, actions, events, questions |
| Session, World, Pathfinding, Units, Towns, Wizards, Spells, Battle, Diplomacy | the new rules, being built to replace Game, see [ARCHITECTURE.md](ARCHITECTURE.md) |
| Tests | all tests |

CMake finds new files by itself on the next build.

## Licence

GPL-3.0, see [LICENSE.md](LICENSE.md).
