# GameUI

Everything a person sees and clicks: screens, widgets, playing events, answers to questions.

The whole picture is in [ARCHITECTURE.md](../../ARCHITECTURE.md). These are the rules for this module.

**Not started.** This folder has only the rules so far. Comes with step 9.

**May use:** GameApi, Engine, Platform, Defs, Core.

## Rules

- **Looks exactly like the original.** A converted screen gives the same picture, pixel by pixel.
- One class per screen, built from widgets, on a stack with one main loop.
- Shows a view and submits actions. Contains no rules: if the UI needs to know whether something is allowed, it asks through GameApi.
- Events are played from a queue, at the speed the player likes. All of them are played before a question is shown.
- Implements `IPlayerDecisions` by opening a screen and running the loop until it is closed.
- In hotseat it changes to the next player's view behind a neutral screen.
- English only.

## Comes from the old code

`AdvsrScr`, `CityScr`, `ItemScrn`, `LoadScr`, `MagicScr`, `MainScr`, `ProdScr`, `SBookScr`, `SCastScr`, `ArmyList`, `CityList`, `UnitList`, `ItemView`, `UnitView`, `WIZVIEW`, `UnitStat`, `MainScr_Maps`, `CITYSCAP`, `MainMenu`, `NewGame` (screens), `INTRO`, `CREDITS`, `Surveyor`, `REPORT`, `LVLMAKE`, `Settings`, `Spells133`, `Spells137`, the drawing parts of `Lair`, `Combat`, `DIPLOMAC`, `CONQUEST`, `HIRE`, `EVENTS`, `Outpost`.
