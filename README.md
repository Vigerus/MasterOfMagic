# Magic

A modern C++ remake of Master of Magic (Simtex, 1994).

It started from [ReMoM](https://github.com/jbalcomb/ReMoM) by Jim Balcomb, a reconstruction of the original game program, and keeps its history. ReMoM aims to match the original exactly; Magic changes the architecture and adds features.

## Build

1. Install Visual Studio 2022 with the C++ workload and its CMake tools.
2. Unpack SDL3 (`SDL3-devel-<version>-VC.zip`) and set its folder in `props/SDL3.props`.
3. Copy the `.LBX` files from your own copy of Master of Magic 1.31 to `assets`. They are not in the repository.
4. Run `GenerateSolution.bat`, open `Magic.sln` and press F5.

The game is built to `bin\Debug` or `bin\Release`.

## Licence

GPL-3.0, see [LICENSE.md](LICENSE.md).
