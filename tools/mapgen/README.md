# mapgen

Makes a new game's world exactly as the C code does and shows it. Nothing is saved.
Needs Python 3 with tkinter (part of the standard Windows installer); no other packages.

## Run

Double-click `mapgen.bat` in the repo root (or `Mapgen.pyw` here), or:

```sh
python3 tools/mapgen                        # --seed N for a certain world, --assets DIR for other LBX files
python3 -m tools.mapgen.tests.test_mapgen   # tests; no window
```

- **Generate** makes a new world from a random seed. The other buttons keep the seed; type one and press Enter to use it.
- **Players** counts you too, so 5 is the game's "Four" opponents.
- **Abundance** is the game's Magic setting. It changes the guards and treasure of nodes, not how many ores there are.
  Everything after the nodes still comes out different, because the later random rolls shift.
- Point at a square to see its terrain, ore, city, or the guards and treasure of a lair.

## Same as the game

A seed gives the world of `ReMoM --seed1 N`, New Game first thing, with difficulty Normal and the wizard of
`assets/test_worldgen.ini` (Rjak's picture, 2 Life, 2 Chaos, 2 Nature, 4 Sorcery books, Artificer, Orc, yellow banner).
The computer wizards are made before the map with the same random numbers, so other choices there give other worlds.

Original bugs are kept, including reads past the end of the map (`overrun.py`).

## Where things are

- `worldgen.py`, `autotile.py`, `terrain_kinds.py`: `MoM/src/MAPGEN.c`. `wizards.py`: `MoM/src/INITGAME.c`.
- `game_data.py` reads wizard presets, units, terrain numbers and river pictures from the C source at startup, and names and
  tile tables from `assets/*.LBX`. The generator's logic is a copy: a change in `MAPGEN.c` has to be made here too.
- `world_view.py` draws the map; `app.py` is the window.
