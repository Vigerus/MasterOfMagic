# Engine

Drawing and sound: pictures, palettes, fonts, shapes, animations, LBX files.

The whole picture is in [ARCHITECTURE.md](../../ARCHITECTURE.md). These are the rules for this module.

**Not converted yet.** The rules describe the target; the code here still breaks some of them. First comes up in step 5.

**May use:** Core, Platform.

## Rules

- Draws what it is told. Knows no units, towns or wizards.
- The picture is 320x200, always.
- The result of a drawing function must stay the same to the pixel.
- New buttons and windows are put together from original blocks at the start of the game.

## Comes from the old code

`MOM_DAT` (all game data) and `LOADSAVE` do not belong here and move to the rules modules and Session. `Fields` and `Input` become part of the widgets in GameUI.
