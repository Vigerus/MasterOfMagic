"""
autotile.py — picks the picture variant of every square: coasts, ranges, rivers, deserts (MoM/src/MAPGEN.c).

Neighbors are numbered as in the C masks: 1 NW, 2 N, 4 NE, 8 E, 16 SE, 32 S, 64 SW, 128 W.
"""
from .grid import HEIGHT, PLANES, WIDTH, index

NEIGHBORS = ((-1, -1), (0, -1), (1, -1), (1, 0), (1, 1), (0, 1), (-1, 1), (-1, 0))

NORTH, EAST, SOUTH, WEST = 1, 2, 4, 8
RIVER_STEPS = {NORTH: (0, -1), EAST: (1, 0), SOUTH: (0, 1), WEST: (-1, 0)}


def _mask(wx, wy, matches, wrap_x):
    """The south edge is not checked, as in the C code: Arcanus' last row looks at Myrror's first."""
    mask = 0
    for bit, (dx, dy) in enumerate(NEIGHBORS):
        x, y = wx + dx, wy + dy
        if y < 0:
            continue
        if not 0 <= x < WIDTH:
            if not wrap_x:
                continue
            x %= WIDTH
        if matches(x, y):
            mask += 1 << bit
    return mask


def _squares():
    for wp in range(PLANES):
        for wy in range(HEIGHT):
            for wx in range(WIDTH):
                yield wx, wy, wp


def autotile(terrain, data):
    """Simtex_Autotiling()"""
    c = data.constants
    terrtype = data.terrtype

    for wx, wy, wp in _squares():
        if terrain[index(wx, wy, wp)] == c.tte_Ocean:
            mask = _mask(wx, wy, lambda x, y: c.tte_Grasslands <= terrain[index(x, y, wp)] <= c.tte_Hills, True)
            if mask:
                terrain[index(wx, wy, wp)] = terrtype[mask]

    def join(base, first, last, offset):
        for wx, wy, wp in _squares():
            if terrain[index(wx, wy, wp)] == base:
                def same(x, y):
                    value = terrain[index(x, y, wp)]
                    return value == base or first <= value <= last
                mask = _mask(wx, wy, same, False)
                if mask:
                    terrain[index(wx, wy, wp)] = offset + terrtype[256 + mask]

    join(c.tte_Mountain, c._Mount0010, c._Mount1001, 0)

    for wx, wy, wp in _squares():
        if terrain[index(wx, wy, wp)] == c.tte_Tundra:
            def other(x, y):
                value = terrain[index(x, y, wp)]
                return value != c.tte_Tundra and not c._Tundra00001000 <= value <= c._TerType_Count
            mask = _mask(wx, wy, other, True)
            if wx + 1 >= WIDTH:
                mask &= ~8          # the C code wraps every neighbor but this one
            if mask:
                terrain[index(wx, wy, wp)] = 600 + terrtype[mask]

    join(c.tte_Hills, c._Hills_0010, c._1Hills2, 16)


def autotile_deserts(terrain, data, kinds):
    """Desert_Autotile(), without its landmass update: nothing reads the landmasses after it."""
    c = data.constants
    deserts = (c.tt_Desert1, c.tt_Desert2, c.tt_Desert3, c.tt_Desert4, c._1Desert)
    for wx, wy, wp in _squares():
        if terrain[index(wx, wy, wp)] in deserts:
            mask = _mask(wx, wy, lambda x, y: y < HEIGHT and not kinds.is_desert(terrain[index(x, y, wp)]), False)
            terrain[index(wx, wy, wp)] = c.tt_Desert_Fst + data.terrtype[mask] - 2 if mask else c.tt_Desert1


class RiverMouths:
    """
    The coast part of River_Autotile(). For a coast square and the mask of rivers touching it: the change
    to its terrain number, the river squares to turn back into grassland, and how far to step back.
    """

    def __init__(self, constants):
        c = vars(constants)
        self.rules = {}

        # Coasts with land on one or two sides: _Shore00001100 with a river to the south is _Shore00001R00.
        by_side = {
            NORTH: (22, 28, 29, 30), EAST: (10, 16, 17, 21), SOUTH: (3, 4, 5, 11), WEST: (12, 19, 20, 23),
        }
        masks = {terrain: [side] for side, terrains in by_side.items() for terrain in terrains}
        for first, (side_1, side_2) in ((34, (NORTH, WEST)), (38, (EAST, SOUTH)), (42, (NORTH, EAST)), (46, (SOUTH, WEST))):
            for terrain in range(first, first + 4):
                masks[terrain] = [side_1, side_2, side_1 | side_2]
        shapes = {value: name[6:] for name, value in c.items()
                  if value < 50 and name.startswith("_Shore") and "R" not in name}
        for terrain, river_masks in masks.items():
            for mask in river_masks:
                shape = list(shapes[terrain])
                for side, digit in ((NORTH, 1), (EAST, 3), (SOUTH, 5), (WEST, 7)):
                    if mask & side:
                        shape[digit] = "R"
                self._add(terrain, mask, c["_Shore" + "".join(shape)] - terrain)
        # the C code has these two the other way round
        self._add(39, EAST | SOUTH, c["_Shore000R1R10"] - 39)
        self._add(40, EAST | SOUTH, c["_Shore001R1R00"] - 40)

        # Coasts with land on opposite or three sides: only one river can stay.
        n, e, s, w = NORTH, EAST, SOUTH, WEST
        for terrain in range(51, c["_Shore01000100"] + 1):
            base = c["_Shore11101110"]
            self._group(terrain, base, {n: c["_Shore1R101110"], s: c["_Shore11101R10"]}, {n | s: (n, s, 1)})
        for terrain in range(c["_Shore10010011"], c["_Shore00111001"] + 1):
            base = c["_Shore10010011"]
            self._group(terrain, base, {e: c["_Shore100R0011"], w: c["_Shore1001001R"]}, {e | w: (w, e, 1)})
        for shape in ("00011111", "10011111", "00111111", "10111111"):
            self._group(c["_Shore" + shape], c["_Shore00011111"],
                        {e: c["_Shore000R1111"], s: c["_Shore00011R11"], w: c["_Shore0001111R"]},
                        {e | s: (s, e, 1), e | w: (w, e, 1), s | w: (w, s, 1), e | s | w: (s, e | s, 1)})
        for shape in ("11000111", "11100111", "11001111", "11101111"):
            self._group(c["_Shore" + shape], c["_Shore11000111"],
                        {n: c["_Shore1R000111"], s: c["_Shore11000R11"], w: c["_Shore1100011R"]},
                        {n | s: (n, s, 1), n | w: (n, w | s, 2), s | w: (w, s, 1), n | s | w: (n, w | s, 2)})
        for shape in ("11110001", "11111001", "11110011", "11111011"):
            self._group(c["_Shore" + shape], c["_Shore11110001"],
                        {n: c["_Shore1R110001"], e: c["_Shore111R0001"], w: c["_Shore1111000R"]},
                        {n | e: (n, e, 1), n | w: (n, w, 2), e | w: (w, e, 1), n | e | w: (n, w | e, 2)})
        for shape in ("01111100", "01111110", "11111100", "11111110"):
            self._group(c["_Shore" + shape], c["_Shore01111100"],
                        {n: c["_Shore0R111100"], e: c["_Shore011R1100"], s: c["_Shore01111R00"]},
                        {n | e: (n, e, 1), n | s: (n, s, 1), e | s: (s, e, 1), n | e | s: (n, e | s, 1)})

        lake = c["_1Lake"]
        self._add(lake, 0, c["_1Desert"] - lake)
        self._group(lake, lake,
                    {n: c["_1LakeRiv_N"], e: c["_1LakeRiv_E"], s: c["_1LakeRiv_S"], w: c["_1LakeRiv_W"]},
                    {n | e: (n, e, 1), n | s: (n, s, 1), e | s: (s, e, 1), n | e | s: (n, e | s, 1),
                     n | w: (n, w, 2), e | w: (w, e, 1), n | e | w: (n, e | w, 2), s | w: (w, s, 2),
                     n | s | w: (n, s | w, 2), e | s | w: (w, e | s, 2), n | e | s | w: (n, e | s | w, 2)})

    def _add(self, terrain, mask, change, removed=0, back=0):
        steps = [step for side, step in RIVER_STEPS.items() if removed & side]
        self.rules[terrain, mask] = (change, steps, back)

    def _group(self, terrain, base, single, several):
        for side, value in single.items():
            self._add(terrain, side, value - base)
        for mask, (kept, removed, back) in several.items():
            self._add(terrain, mask, single[kept] - base, removed, back)


def autotile_rivers(terrain, data, kinds, rng, wp):
    """River_Autotile()"""
    c = data.constants
    mouths = RiverMouths(c).rules

    def near(wx, wy, matches):
        return sum(side for side, (dx, dy) in RIVER_STEPS.items() if matches(terrain[index(wx + dx, wy + dy, wp)]))

    wy = 0
    while wy < HEIGHT:
        wx = 0
        while wx < WIDTH:
            square = index(wx, wy, wp)
            terrain_type = terrain[square]
            if kinds.is_river(terrain_type):
                mask = near(wx, wy, lambda value: kinds.is_ocean(value) or kinds.is_river(value))
                terrain[square] = data.river_types[mask][rng.random(4) - 1]
            else:
                rule = mouths.get((terrain_type, near(wx, wy, kinds.is_river)))
                if rule:
                    change, removed, back = rule
                    terrain[square] = terrain_type + change
                    for dx, dy in removed:
                        terrain[index(wx + dx, wy + dy, wp)] = c.tte_Grasslands
                    if back:
                        wx -= back
                        wy -= 1
            wx += 1
        wy += 1
