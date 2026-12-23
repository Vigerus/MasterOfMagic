"""terrain_kinds.py — what a terrain number is (the Square_Is_*_NewGame() functions in MoM/src/MAPGEN.c)."""


class TerrainKinds:
    def __init__(self, constants):
        c = constants
        self.constants = c
        self.count = c.TerType_Count
        numbers = range(self.count)

        self._forest = {c.tt_Forest1, c.tt_Forest2, c.tt_Forest3}
        self._swamp = {c.tt_Swamp1, c.tt_Swamp2, c.tt_Swamp3}
        self._grassland = {c.tt_Grasslands1, c.tt_Grasslands2, c.tt_Grasslands3, c.tt_Grasslands4, c.tt_BugGrass}
        self._mountain = {c.tt_Mountain1, *range(c.tt_Mountains_Fst, c.tt_Mountains_Lst + 1)}
        self._hills = {c.tt_Hills1, *range(c.tt_Hills_Fst, c.tt_Hills_Lst + 1)}
        self._desert = {c.tt_Desert1, c.tt_Desert2, c.tt_Desert3, c.tt_Desert4, *range(c.tt_Desert_Fst, c.tt_Desert_Lst + 1)}
        self._tundra = {c.tt_Tundra1, c.tt_Tundra2, c.tt_Tundra3, *range(c.tt_Tundra_1st, c.tt_Tundra_Last + 1)}
        self._river = {n for n in numbers if (c.tt_Forest3 < n < c.tt_Lake2 or c.tt_Shore2F_end < n < c.tt_Mountains_Fst
                                              or c.tt_Shore2_end < n < c.tt_Shore3_1st)}
        self._river.add(c.TT_RIVER_PLACEHOLDER % self.count)
        # anything the game counts as water, coasts included
        self._ocean = {n for n in numbers if n != c.tt_BugGrass and (
            n < c.tt_Grasslands1 or c.tt_RiverM_end < n < c.tt_Rivers_1st
            or c.tt_Desert_Lst < n < c.tt_4WRiver1 or c.tt_4WRiver5 < n < c.tt_Tundra_1st)}
        self._names = (
            (self._forest, "Forest"), (self._swamp, "Swamp"), (self._mountain, "Mountain"), (self._hills, "Hills"),
            (self._desert, "Desert"), (self._tundra, "Tundra"), (self._river, "River"), ({c.tt_Ocean, c.tt_OceanAnim}, "Ocean"),
            (self._ocean, "Shore"), ({c.tt_SorceryNode}, "Sorcery node"), ({c.tt_NatureNode}, "Nature node"),
            ({c.tt_ChaosNode}, "Chaos node"), (self._grassland, "Grassland"),
        )

    def _is(self, terrain, numbers):
        # C's % keeps the sign, and a negative number (only met outside the map) counts as ocean
        return terrain % self.count in numbers if terrain >= 0 else numbers is self._ocean

    def is_ocean(self, terrain):
        return self._is(terrain, self._ocean)

    def is_river(self, terrain):
        return self._is(terrain, self._river)

    def is_forest(self, terrain):
        return self._is(terrain, self._forest)

    def is_mountain(self, terrain):
        return self._is(terrain, self._mountain)

    def is_hills(self, terrain):
        return self._is(terrain, self._hills)

    def is_swamp(self, terrain):
        return self._is(terrain, self._swamp)

    def is_desert(self, terrain):
        return self._is(terrain, self._desert)

    def is_grassland(self, terrain):
        return self._is(terrain, self._grassland)

    def is_bad_river_mouth(self, terrain):
        return terrain > 0 and self.constants._Shore10111000 <= terrain % self.count <= self.constants._Shore10101111

    def food(self, terrain):
        """Square_Food2_NewGame(), for the plain terrain the map has while capitals are placed"""
        c = self.constants
        if terrain in self._grassland:
            return 3
        if terrain in (c.tt_SorceryNode, c.tt_NatureNode):
            return 4
        return 1 if terrain in self._forest or terrain == c.tt_Hills1 else 0

    def name(self, terrain):
        return next((name for numbers, name in self._names if terrain in numbers), "")
