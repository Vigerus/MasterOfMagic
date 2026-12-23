# Magic

A modern C++ remake of Master of Magic (Simtex, 1994).

It started from [ReMoM](https://github.com/jbalcomb/ReMoM) by Jim Balcomb, a reconstruction of the original game program, and keeps its history. ReMoM aims to match the original exactly; Magic changes the architecture and adds features.

## Build

1. Install Visual Studio 2022 with the C++ workload and its CMake tools.
2. Unpack SDL3 (`SDL3-devel-<version>-VC.zip`) and set its folder in `props/SDL3.props`.
3. Copy your original Master of Magic 1.31, with all its files, to `Original`. Git ignores them.
4. Run `GenerateSolution.bat`, open `Magic.sln` and press F5.

The game is built to `bin\Debug` or `bin\Release`. `Magic.ini` next to it says where `Original` (`original_dir`) and `Data` (`data_dir`, Magic's own files) are; new copies come from `config\Magic.ini`.

## Licence

GPL-3.0, see [LICENSE.md](LICENSE.md).
