# mompedia

Standalone viewer for every unit and hero, drawn like the game's own unit window.
Needs Python 3 with tkinter (part of the standard Windows installer); no other packages.

## Run

Double-click `mompedia.bat` in the repo root (or `Mompedia.pyw` here), or:

```sh
python3 tools/mompedia                    # --assets DIR for another set of LBX files
python3 -m tools.mompedia.tests.test_mompedia   # tests; no window
```

The search box matches names, races, realms and abilities (`troll regeneration`, `first strike`).

## Where the data comes from

Everything is read at startup, so an edit to the game's tables shows up on the next launch.

- Stats, hero templates, ability icons, race names: the C tables in `UNITTYPE.c`, `NewGame.c`, `UnitView.c`, `RACETYPE.c`, `MOM_DAT.c`.
- Pictures, fonts, palette, hero names, ability descriptions: `assets/*.LBX`.

`HERO_TITLE_FIXES` and `ATTACK_FLAG_NAMES` in `unit_data.py` replace names those tables have wrong.

## Differences from the game's window

- All abilities are listed; the panel grows instead of paging.
- A stat above 20 also gets a number, since only 20 icons fit.
- Cost is the full cost, without a city's discount.
- Heroes show base stats and their fixed abilities; the random picks of a new game are mentioned beside the panel.
