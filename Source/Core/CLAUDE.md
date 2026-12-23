# Core

Basics without any knowledge of a game: log, crash reports, ini files, `FArchive`, `TDelegate`, random numbers.

The whole picture is in [ARCHITECTURE.md](../../ARCHITECTURE.md). These are the rules for this module.

**New:** `Archive.h` (`FArchive`), `Delegate.h` (`TDelegate`), `StrongId.h` (`TStrongId`, `FIdGenerator`), `RandomGenerator.h` (`IRandom`, `FRandom`, `RollWeighted`).

**The rest is not converted yet.** The rules describe the target; the `STU_` files still break some of them. Comes up in step 5.

**May use:** Nothing.

## Rules

- Nothing about Master of Magic. If a name of a unit or wizard appears here, it is in the wrong place.
- `FArchive` works both ways and gives blocks a name and a version.
- `TDelegate` has any number of listeners and no return value. A listener that is destroyed is removed by itself.
- Random numbers are a class that is passed in and can be saved. No global generator.
- `FRandom` gives the same numbers as `Random()` of the old code for the same seed. A test makes sure of it.
- No `std::min` or `std::max` in a `Public` header: `windows.h` has macros with these names.
- The log may be used from everywhere.

## Comes from the old code

`STU_*`. The parts that know the game (`STU_GD_MoM`, `STU_VLD`, `STU_WRLD`, `STU_TST`, `AI_METRICS`, `gd_*`) move to Tests or go away.
