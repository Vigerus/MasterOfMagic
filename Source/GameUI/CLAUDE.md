# GameUI

Everything a person sees and clicks: screens, widgets, playing events, answers to questions.

The whole picture is in [ARCHITECTURE.md](../../ARCHITECTURE.md). These are the rules for this module.

**Not started.** This folder has only the rules so far. Starts after lairs, Pathfinding and Wizards are finished and connected: first the widgets, then the Load/Save screen (step 12), then hotseat (step 9).

**May use:** GameApi, Engine, Platform, Defs, Core.

## Rules

- **Looks exactly like the original.** A converted screen gives the same picture, pixel by pixel.
- One class per screen, built from widgets, on a stack with one main loop.
- Shows a view and submits actions. Contains no rules: if the UI needs to know whether something is allowed, it asks through GameApi.
- Events are played from a queue, at the speed the player likes. All of them are played before a question is shown.
- Implements `IPlayerDecisions` by opening a screen and running the loop until it is closed.
- **A new screen or window needs a picture first:** a 320x200 mock-up from original blocks, approved by Łukasz. No code before that.
- The first converted screen is Load/Save. It proves the widgets, pixel by pixel, before anything new is made with them.
- Positions and pictures of widgets are in the class of the screen, not in data files.
- Old screens with their own loops and new screens live side by side until all are converted.
- In hotseat it changes to the next player's view behind the hand-over screen: portrait and name of the next wizard on a dark background, click to go on. When it is needed is in ARCHITECTURE.md, part 7.
- What happened since a player's last turn is shown in the original message window, one message after another.
- English only.

## Comes from the old code

`AdvsrScr`, `CityScr`, `ItemScrn`, `LoadScr`, `MagicScr`, `MainScr`, `ProdScr`, `SBookScr`, `SCastScr`, `ArmyList`, `CityList`, `UnitList`, `ItemView`, `UnitView`, `WIZVIEW`, `UnitStat`, `MainScr_Maps`, `CITYSCAP`, `MainMenu`, `NewGame` (screens), `INTRO`, `CREDITS`, `Surveyor`, `REPORT`, `LVLMAKE`, `Settings`, `Spells133`, `Spells137`, the drawing parts of `Lair`, `Combat`, `DIPLOMAC`, `CONQUEST`, `HIRE`, `EVENTS`, `Outpost`.
