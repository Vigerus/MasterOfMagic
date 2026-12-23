# Magic

The program players start. `FGameInstance` creates Platform, Engine, static data and settings, and connects a session with the UI.

The whole picture is in [ARCHITECTURE.md](../../ARCHITECTURE.md). These are the rules for this module.

**Not converted yet.** The rules describe the target; the code here still breaks some of them. First comes up in step 2.

**May use:** Everything except the rules modules; of those only Session.

## Rules

- Puts things together and contains no logic of its own.
- `MOM_main` creates the `FGameInstance` and runs it, nothing more.
- Nothing it creates is a global.

## Comes from the old code

`Init`, `LOADER`, `MOM_SCR`, `ALLOC`, `MGC_DATA` in Game; `Magic_Init` here.
