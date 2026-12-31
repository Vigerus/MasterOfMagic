# Magic

The program players start. `FGameInstance` creates Platform, Engine, static data and settings, and connects a session with the UI.

The whole picture is in [ARCHITECTURE.md](../../ARCHITECTURE.md). These are the rules for this module.

**Started:** `FGameInstance` loads the engine and the static data, runs the old screens one by one, and creates a session when a game is started or loaded (`FNextStep`). In the main menu there is none. `main()` with the settings and the command line, and `Init_Engine()`, are still old code.

**May use:** Everything except the rules modules; of those only Session.

## Rules

- Puts things together and contains no logic of its own.
- `MOM_main` creates the `FGameInstance` and runs it, nothing more.
- Nothing it creates is a global.

## Comes from the old code

`Init`, `LOADER`, `MOM_SCR`, `ALLOC`, `MGC_DATA` in Game; `Magic_Init` here.
