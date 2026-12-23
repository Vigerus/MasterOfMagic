"""
worldgen.py — makes a new game's world exactly as Init_New_Game() does (MoM/src/MAPGEN.c).

Every random roll is made in the same order as in the C code, original bugs included, so a seed gives the same
world in both. Left out is what changes neither the map nor the rolls: units, city buildings, movement costs.
"""
from .autotile import autotile, autotile_deserts, autotile_rivers
from .grid import (ARCANUS, HEIGHT, MAP_SIZE, MYRROR, PLANE_SIZE, PLANES, WIDTH, index, map_range, wrapped_distance,
                   wrapped_path)
from .overrun import surround_specials, surround_terrain
from .rng import Rng
from .terrain_kinds import TerrainKinds
from .wizards import create_wizards

SMALL, MEDIUM, LARGE = range(3)
WEAK, NORMAL, POWERFUL = range(3)

DIFFICULTY = 2                          # god_Normal
MAX_PLAYERS = 6
NEUTRAL_PLAYER = 5
TOWER_COUNT = 6
NODE_COUNT = 30
ARCANUS_NODE_COUNT = 16
STRONG_LAIR_COUNT = 25
WEAK_LAIR_COUNT = 32
RIVER_COUNT = 10

SORCERY_NODE, NATURE_NODE, CHAOS_NODE = range(3)
LAIR_TOWER, LAIR_CHAOS_NODE, LAIR_NATURE_NODE, LAIR_SORCERY_NODE, LAIR_CAVE, _, LAIR_ANCIENT_TEMPLE, _, _, LAIR_RUINS, \
    LAIR_FALLEN_TEMPLE = range(11)
FIRST_MONSTER = 150

SPECIAL_WILD_GAME = 0x40
SPECIAL_NIGHTSHADE = 0x80
IRON, COAL, SILVER, GOLD, GEMS, MITHRIL, ADAMANTIUM, QUORK, CRYSX = range(1, 10)
DESERT_SPECIALS = [GEMS] * 6 + [QUORK] * 3 + [CRYSX]
HILLS_SPECIALS = [IRON] * 5 + [SILVER] * 3 + [COAL] * 2 + [IRON, COAL, SILVER] + [GOLD] * 4 + [MITHRIL] * 2 + [ADAMANTIUM]
MOUNTAIN_SPECIALS = ([IRON] * 3 + [SILVER] * 2 + [COAL] * 4 + [GOLD, IRON, SILVER, COAL] + [GOLD] * 2 + [MITHRIL] * 3
                     + [ADAMANTIUM] * 2)

ROAD = 0x08
ENCHANTED_ROAD = 0x10

# south, west, north, east, stay
STEPS = ((0, 1), (-1, 0), (0, -1), (1, 0), (0, 0))


class Site:
    def __init__(self, wx, wy, wp):
        self.wx = wx
        self.wy = wy
        self.wp = wp


class Node(Site):
    power = 0
    type = SORCERY_NODE
    aura = ()


class Lair(Site):
    type = LAIR_TOWER
    guards = ()             # up to two (unit type, count)
    gold = 0
    mana = 0
    special = 0             # Spell_n_Special: 1..4 spell rarity, 5 spellbook, 6 retort
    prisoner = False
    items = ()


class City(Site):
    name = ""
    race = 0
    owner = NEUTRAL_PLAYER
    population = 0


class World:
    """seed: 32-bit; land_size: SMALL..LARGE; magic: WEAK..POWERFUL; player_count: 2..5 with the human"""

    def __init__(self, data, seed, land_size=MEDIUM, magic=NORMAL, player_count=5, human_race=None):
        self.data = data
        self.seed = seed
        self.land_size = land_size
        self.magic = magic
        self.player_count = player_count
        self.human_race = data.constants.rt_Orc if human_race is None else human_race
        self.kinds = TerrainKinds(data.constants)
        self.rng = Rng(seed)
        self.random = self.rng.random

        self.terrain = [0] * MAP_SIZE
        self.landmasses = [0] * MAP_SIZE
        self.specials = [0] * MAP_SIZE
        self.flags = [0] * MAP_SIZE
        self.next_landmass = 1
        self.nodes = []
        self.towers = []
        self.lairs = []
        self.fortresses = {}
        self.cities = []

        for _ in range(66):         # Randomize_Book_Heights(), on the New Game screen
            self.random(3)
        self.wizards = create_wizards(self.rng, data, player_count)
        self._generate()

    def _generate(self):
        """Init_New_Game()"""
        for step in (self._generate_landmasses, self._set_base_terrain, self._set_climate):
            for wp in range(PLANES):
                step(wp)
        self._generate_nodes()
        self._rebalance_nodes(ARCANUS, 9, 6)
        self._rebalance_nodes(MYRROR, 4, 3)
        self._generate_towers()
        for wp in range(PLANES):
            self._extend_islands(wp)
        self._generate_lairs()
        self._generate_capitals()
        surround_terrain(self.terrain, self.landmasses)
        surround_specials(self.specials)
        for step in (self._generate_neutral_cities, self._generate_specials, self._generate_roads):
            for wp in range(PLANES):
                step(wp)
        autotile(self.terrain, self.data)
        for _ in range(RIVER_COUNT):
            for wp in range(PLANES):
                for _ in range(2000):
                    if self._generate_river(wp):
                        break
        for wp in range(PLANES):
            autotile_rivers(self.terrain, self.data, self.kinds, self.rng, wp)
        autotile_deserts(self.terrain, self.data, self.kinds)
        self._shuffle_terrain()
        self._animate_oceans()

    # --- land ---

    def _add_to_landmass(self, wx, wy, wp):
        """Build_Landmass(): joins the landmasses that this square connects"""
        landmasses = self.landmasses
        square = index(wx, wy, wp)
        touching = [landmasses[square + offset] for offset in (0, -61, -60, -59, -1, 1, 59, 60, 61)]
        touching = [landmass for landmass in touching if landmass]
        if not touching:
            landmasses[square] = self.next_landmass & 0xFF
            self.next_landmass += 1
            return
        first = touching[0]
        for other in set(touching) - {first}:
            for itr in range(wp * PLANE_SIZE, (wp + 1) * PLANE_SIZE):
                if landmasses[itr] == other:
                    landmasses[itr] = first
        landmasses[square] = first

    def _generate_landmasses(self, wp):
        """Heights first: every step of a random walk raises its square by one."""
        random, terrain = self.random, self.terrain
        needed = (360, 480, 720)[self.land_size]
        base_length = (5, 10, 20)[self.land_size]
        generated = 0
        sections_left = 8
        used_sections = set()
        while generated <= needed:
            last_step = None
            run_length = 1
            while True:
                base_wx = 6 + random(46)
                base_wy = 6 + random(26)
                if sections_left <= 0:
                    break
                section = (base_wy // 11, base_wx // 16)
                if section not in used_sections:
                    used_sections.add(section)
                    sections_left -= 1
                    break
            for start_wx, start_wy in STEPS[:2 + random(3)]:
                length = base_length + random(10)
                wx, wy = base_wx + start_wx, base_wy + start_wy
                walked = 0
                while walked < length and generated <= needed:
                    square = index(wx, wy, wp)
                    if terrain[square] == 0:
                        generated += 1
                    terrain[square] += 1
                    self._add_to_landmass(wx, wy, wp)
                    while True:
                        step = random(4) - 1
                        if step == last_step:
                            if random(run_length * 2) != 1:
                                continue
                            run_length += 1
                        else:
                            run_length = 1
                        last_step = step
                        next_wx, next_wy = wx + STEPS[step][0], wy + STEPS[step][1]
                        if 2 <= next_wx < WIDTH - 2 and 4 <= next_wy < HEIGHT - 4:
                            wx, wy = next_wx, next_wy
                            walked += 1
                            break
                        last_step = None

    def _set_base_terrain(self, wp):
        """Translate_Heightmap_To_Base_Terrain_Types(), Add_Tundra()"""
        c, random, terrain = self.data.constants, self.random, self.terrain
        for square in range(wp * PLANE_SIZE, (wp + 1) * PLANE_SIZE):
            height = terrain[square]
            if height == 0:
                continue
            if height >= 6:
                terrain[square] = c.tt_Mountain1
            elif height >= 4:
                terrain[square] = c.tt_Hills1
            elif height >= 2 or random(4) == 1:
                terrain[square] = c.tt_Forest1
            else:
                terrain[square] = c.tt_Grasslands1

        for wx in range(WIDTH):
            terrain[index(wx, 0, wp)] = c.tt_Tundra1
            terrain[index(wx, HEIGHT - 1, wp)] = c.tt_Tundra1
            for wy in (1, HEIGHT - 2):
                if random(4) == 1:
                    for tundra_wx in range(wx, min(wx + random(4), WIDTH)):
                        terrain[index(tundra_wx, wy, wp)] = c.tt_Tundra1

    def _set_climate(self, wp):
        """Generate_Climate_Terrain_Types()"""
        c, random, terrain = self.data.constants, self.random, self.terrain
        for row in range(2, 8):
            for wx in range(WIDTH):
                for wy in (row, HEIGHT - 1 - row):
                    square = index(wx, wy, wp)
                    if terrain[square] in (c.tt_Grasslands1, c.tt_Forest1) and 2 + random(8) >= row:
                        terrain[square] = c.tt_Tundra1

        for _ in range(8):
            wx = 2 + random(WIDTH - 6)
            wy = 8 + random(HEIGHT - 16)
            self._grow_patch(wx, wy, wp, c.tt_Desert1, 4, 6, lambda value: value != c.tt_Ocean)
        for _ in range(8):
            wx = 1 + random(WIDTH - 4)
            wy = 10 + random(HEIGHT - 20)
            self._grow_patch(wx, wy, wp, c.tt_Swamp1, 2, 3, lambda value: value == c.tt_Forest1)

    def _grow_patch(self, base_wx, base_wy, wp, patch, min_length, extra_length, can_replace):
        random, terrain = self.random, self.terrain
        square = index(base_wx, base_wy, wp)
        if terrain[square] == self.data.constants.tt_Forest1:
            terrain[square] = patch
        for start_wx, start_wy in STEPS:
            wx, wy = base_wx + start_wx, base_wy + start_wy
            for _ in range(min_length + random(extra_length)):
                step_wx, step_wy = STEPS[random(4) - 1]
                wx = (wx + step_wx) % WIDTH
                wy = (wy + step_wy) % HEIGHT
                if can_replace(terrain[index(wx, wy, wp)]):
                    terrain[index(wx, wy, wp)] = patch

    # --- nodes and towers ---

    def _generate_nodes(self):
        random = self.random
        while len(self.nodes) < NODE_COUNT:
            itr = len(self.nodes)
            if itr < ARCANUS_NODE_COUNT:
                wp = ARCANUS
                wx = itr % 5 * 12 + random(24) - 1
                wy = itr // 5 * 10 + random(20) - 1
                ocean_odds = 40
            else:
                wp = MYRROR
                # C division: the first four are -4..-1 squares-of-12 to the left, in the top row
                column, row = (itr - 20, 0) if itr < 20 else ((itr - 20) % 5, (itr - 20) // 5)
                wx = column * 12 + random(24) - 1
                wy = row * 20 + random(40) - 1
                ocean_odds = 25
            if wx >= WIDTH:
                wx -= WIDTH
            if wy >= HEIGHT:
                wy -= HEIGHT
            if wx < 0:
                wx += WIDTH
            if not (3 <= wx < WIDTH - 3 and 2 <= wy < HEIGHT - 3):
                continue
            # Myrror's nodes look at Arcanus' terrain too
            if self.terrain[index(wx, wy, ARCANUS)] == 0 and random(ocean_odds) != 1:
                continue
            if any(node.wp == wp and wrapped_distance(wx, wy, node.wx, node.wy) < 3 for node in self.nodes):
                continue
            node = Node(wx, wy, wp)
            node.power = 4 + random(6) if wp == ARCANUS else 9 + random(11)
            node.aura = self._make_aura(node)
            if any(square in other.aura for other in self.nodes for square in node.aura):
                continue
            self._set_node_type(node)
            self.nodes.append(node)

    def _make_aura(self, node):
        random = self.random
        aura = [(node.wx, node.wy)]
        while len(aura) < node.power:
            step_wx = STEPS[random(4) - 1][0]
            step_wy = STEPS[random(4) - 1][1]
            if len(aura) >= 9:
                step_wx *= random(2)
                step_wy *= random(2)
            wx, wy = node.wx + step_wx, node.wy + step_wy
            if (wx, wy) not in aura and 0 < wx < WIDTH - 1 and 0 < wy < HEIGHT - 1:
                aura.append((wx, wy))
        return aura

    def _set_node_type(self, node):
        """OGBUG: the terrain under the aura is counted, but the counts are overwritten by the rolls."""
        sorcery, chaos, nature = self.random(25), self.random(15), self.random(15)
        if chaos > sorcery and chaos > nature:
            node.type = CHAOS_NODE
        else:
            node.type = SORCERY_NODE if sorcery > nature else NATURE_NODE
        self._put_node(node)

    def _put_node(self, node):
        c = self.data.constants
        self.terrain[index(node.wx, node.wy, node.wp)] = (c.tt_SorceryNode, c.tt_NatureNode, c.tt_ChaosNode)[node.type]
        self._add_to_landmass(node.wx, node.wy, node.wp)

    def _rebalance_nodes(self, wp, max_sorcery, wanted):
        """Rebalance_Node_Types()"""
        types = [node.type for node in self.nodes if node.wp == wp]
        if types.count(SORCERY_NODE) <= max_sorcery:
            return
        for node_type in (CHAOS_NODE, NATURE_NODE):
            missing = wanted - types.count(node_type)
            while missing > 0:
                node = self.nodes[self.random(NODE_COUNT) - 1]
                if node.wp == wp and node.type == SORCERY_NODE:
                    node.type = node_type
                    self._put_node(node)
                    missing -= 1

    def _generate_towers(self):
        random, terrain = self.random, self.terrain
        tries = 0           # uninitialized in the original game
        min_distance = 10
        while len(self.towers) < TOWER_COUNT:
            tries += 1
            if tries > 500:
                tries = 450
                min_distance -= 1
            wx = 2 + random(54)
            wy = 2 + random(34)
            if terrain[index(wx, wy, ARCANUS)] == 0 and terrain[index(wx, wy, MYRROR)] == 0 and random(40) > 1:
                continue
            if any(wrapped_distance(wx, wy, tower.wx, tower.wy) < min_distance for tower in self.towers):
                continue
            if any(wrapped_distance(wx, wy, node.wx, node.wy) < 4 for node in self.nodes):
                continue
            self.towers.append(Site(wx, wy, ARCANUS))
            for wp in range(PLANES):
                self._add_to_landmass(wx, wy, wp)
                terrain[index(wx, wy, wp)] = self.data.constants.tt_Grasslands1

    def _extend_islands(self, wp):
        """Gives nodes and towers that stand alone in the ocean some land."""
        c, random, terrain = self.data.constants, self.random, self.terrain
        nodes = (c.tt_SorceryNode, c.tt_NatureNode, c.tt_ChaosNode)
        towers = {(tower.wx, tower.wy) for tower in self.towers}
        node_squares = {(node.wx, node.wy) for node in self.nodes if node.wp == wp}
        for wy in range(1, HEIGHT - 1):
            for wx in range(1, WIDTH - 1):
                if terrain[index(wx, wy, wp)] not in nodes and (wx, wy) not in towers:
                    continue
                if not all(self.kinds.is_ocean(terrain[index(wx + dx, wy + dy, wp)]) for dx, dy in STEPS[:4]):
                    continue
                if random(3) == 1:
                    continue
                for _ in range(1 + random(8)):
                    dx = random(3) - 2
                    dy = random(3) - 2
                    land = (wx + dx, wy + dy)
                    if (dx, dy) == (0, 0) or land in towers or land in node_squares:
                        continue
                    # OGBUG: the C code numbers the neighbors wrong; only these three can ever become land
                    if (dx, dy) == (-1, 1):
                        convert = terrain[index(wx - 1, wy + 2, wp)] != 0 or terrain[index(wx - 2, wy + 1, wp)] != 0
                    else:
                        convert = (dx, dy) in ((1, 0), (0, 1))
                    if convert:
                        self._add_to_landmass(*land, wp)
                        terrain[index(*land, wp)] = c.tt_Grasslands1

    # --- lairs ---

    def _generate_lairs(self):
        random = self.random
        for tower in self.towers:
            self._create_lair(tower.wx, tower.wy, ARCANUS, LAIR_TOWER, 650 + 50 * random(11))
        for lair in self.lairs[:TOWER_COUNT]:
            twin = Lair(lair.wx, lair.wy, MYRROR)
            twin.__dict__.update(lair.__dict__, wp=MYRROR)
            self.lairs.append(twin)
        for node in self.nodes:
            lair_type = (LAIR_SORCERY_NODE, LAIR_NATURE_NODE, LAIR_CHAOS_NODE)[node.type]
            budget = node.power * node.power * (4 + random(11)) * (self.magic + 1) // 2
            self._create_lair(node.wx, node.wy, node.wp, lair_type, budget)
        for count, budgets in ((STRONG_LAIR_COUNT, (lambda: 50 + random(29) * 50, lambda: 100 + random(24) * 100)),
                               (WEAK_LAIR_COUNT, (lambda: random(10) * 10, lambda: random(20) * 10))):
            wanted = len(self.lairs) + count
            while len(self.lairs) < wanted:
                wp = random(2) - 1
                wx = 2 + random(WIDTH - 6)
                wy = 2 + random(HEIGHT - 6)
                if self.kinds.is_ocean(self.terrain[index(wx, wy, wp)]):
                    continue
                if any(wrapped_distance(wx, wy, lair.wx, lair.wy) < 2 for lair in self.lairs):
                    continue
                self._create_lair(wx, wy, wp, None, budgets[wp]())

    def _create_lair(self, wx, wy, wp, lair_type, budget):
        """Create_Lair(); lair_type None picks one of the seven kinds that are not a node or tower"""
        c, random = self.data.constants, self.random
        budget = budget * (DIFFICULTY + 1) // 4
        lair = Lair(wx, wy, wp)
        self.lairs.append(lair)
        is_tower = lair_type == LAIR_TOWER
        lair.type = LAIR_CAVE + random(7) - 1 if lair_type is None else lair_type
        if is_tower:
            race = (c.rt_Death, c.rt_Death, c.rt_Chaos, c.rt_Life, c.rt_Nature, c.rt_Sorcery)[random(6) - 1]
        elif lair_type is not None:
            race = {LAIR_SORCERY_NODE: c.rt_Sorcery, LAIR_NATURE_NODE: c.rt_Nature, LAIR_CHAOS_NODE: c.rt_Chaos}[lair_type]
        elif lair.type in (LAIR_ANCIENT_TEMPLE, LAIR_RUINS, LAIR_FALLEN_TEMPLE):
            race = c.rt_Life if random(4) == 4 else c.rt_Death
        else:
            random(5)
            race = c.rt_Nature      # OGBUG: the C switch has no breaks, so every roll ends up here

        value = 0
        guard = self._choose_guard(race, budget, 4, None)
        if guard:
            count = budget // guard.cost & 0xFF
            if count > 1 and random(2) == 1:
                count -= 1
            count = min(count, 8)
            lair.guards = ((guard.index, count),)
            value = guard.cost * count
            budget -= value
            second = self._choose_guard(race, budget, 10 - count, guard)
            if second:
                second_count = min(budget // second.cost & 0xFF, 9 - count)
                lair.guards += ((second.index, second_count),)
                value += second.cost * second_count // 2
        self._add_treasure(lair, value, is_tower)

    def _choose_guard(self, race, budget, max_share, other):
        """The most expensive monster of the realm that a random share of the budget pays for"""
        monsters = [unit for unit in self.data.units[FIRST_MONSTER:]
                    if unit.race == race and unit.transport == 0 and unit is not other]
        for _ in range(199):
            share = budget // self.random(max_share)
            affordable = [unit for unit in monsters if 0 < unit.cost < share]
            if affordable:
                return max(affordable, key=lambda unit: unit.cost)
        self.random(max_share)      # the 200th try counts as a failure even if it finds one
        return None

    def _add_treasure(self, lair, value, is_tower):
        random = self.random
        value = value * 4 // (DIFFICULTY + 1)
        value = value * (49 + random(76) if lair.wp == ARCANUS else 75 + random(100)) // 100
        value = max(value, 50)
        if is_tower:
            lair.special = random(4)
            value -= lair.special * lair.special * 50 - 100
        items = []
        while value >= 50:
            roll = random(15) - 1
            if roll <= 3:
                amount = min(random(20) * 10, value) // 10 * 10
                value -= 200
                if roll <= 1:
                    lair.gold += amount
                else:
                    lair.mana += amount
            elif roll <= 8:
                if len(items) < 3 and value >= 300:
                    price = min(300 + random(27) * 100, value) // 10 * 10
                    value -= price
                    items.append(price)
            elif roll == 9:
                if value >= 400 and not lair.prisoner:
                    lair.prisoner = True
                    value -= 1000
            elif roll <= 12:
                rarity = random(4)
                if rarity * rarity * 50 <= value and lair.special < 4:
                    value -= rarity * rarity * 50
                    lair.special = min(lair.special + rarity, 4)
            else:
                random(4)
                if value >= 1000:
                    lair.special = 6 if value >= 2000 else 5
                    value -= 3000
        lair.items = tuple(items)
        if lair.special > 4:
            lair.gold = lair.mana = 0
            lair.items = ()
            lair.prisoner = False

    # --- cities ---

    def _generate_capitals(self):
        """Generate_Home_Cities()"""
        fortress_distance = 16
        site_distance = 8
        while True:
            fortress_distance = max(fortress_distance - 1, 10)
            site_distance = max(site_distance - 1, 1)
            if self._try_capitals(fortress_distance, site_distance):
                return

    def _try_capitals(self, fortress_distance, site_distance):
        """Places all six fortresses, even with fewer players. False: relax the distances and start over."""
        random = self.random
        tries = 0
        small_sites = 0
        player = 0
        retry = False           # the C code jumps back into the loop body, past its end test
        while True:
            if not retry and not (player < MAX_PLAYERS and tries < 1000):
                if tries >= 1000:
                    return False
                if self._found_capitals(wx, wy, wp):
                    return True
            retry = True
            tries += 1
            wp = MYRROR if player < self.player_count and self.wizards[player].myrran else ARCANUS
            wx = 2 + random(WIDTH - 6)
            wy = 2 + random(HEIGHT - 6)
            if tries < 1000 and not self._is_free_site(wx, wy, wp, player, fortress_distance, site_distance):
                continue
            if self._max_city_size(wx, wy, wp) < 8 - player // 3:
                small_sites += 1
                if small_sites > 500:
                    player = 0
                    retry = False
                continue
            self.fortresses[player] = Site(wx, wy, wp)
            player += 1
            retry = False

    def _is_free_site(self, wx, wy, wp, player, fortress_distance, site_distance):
        if self.terrain[index(wx, wy, wp)] == 0:
            return False
        near = site_distance // 2
        fortresses = [self.fortresses[itr] for itr in range(player)]
        return not (
            any(site.wp == wp and wrapped_distance(wx, wy, site.wx, site.wy) < fortress_distance for site in fortresses)
            or any(site.wp == wp and wrapped_distance(wx, wy, site.wx, site.wy) < near for site in self.nodes + self.lairs)
            or any(map_range(wx, wy, site.wx, site.wy) < near for site in self.towers))

    def _max_city_size(self, city_wx, city_wy, wp):
        """City_Maximum_Size_NewGame()"""
        food = 0
        for dy in range(-2, 3):
            if not 0 <= city_wy + dy < HEIGHT:
                continue
            reach = 1 if abs(dy) == 2 else 2
            for wx in range(city_wx - reach, city_wx + reach + 1):
                if wx < 0:
                    wx += WIDTH
                if wx > WIDTH:          # OGBUG: misses wx == 60
                    wx -= WIDTH
                food += self.kinds.food(self.terrain[index(wx, city_wy + dy, wp)])
        return food // 2

    def _found_capitals(self, last_wx, last_wy, last_wp):
        """False when a High Elf capital is refused: one more fortress site is rolled, then all races again."""
        c, random = self.data.constants, self.random
        self.cities = []
        for player, wizard in enumerate(self.wizards):
            if player == 0:
                race = self.human_race
            elif wizard.myrran:
                race = (c.rt_Beastmen, c.rt_Dark_Elf, c.rt_Draconian, c.rt_Dwarf, c.rt_Troll)[random(5) - 1]
            else:
                race = (c.rt_Barbarian, c.rt_Gnoll, c.rt_Halfling, c.rt_High_Elf, c.rt_High_Men, c.rt_Klackon,
                        c.rt_Lizardman, c.rt_Nomad, c.rt_Orc)[random(9) - 1]
                # OGBUG: tests the last fortress site rolled, not this capital's square
                if race == c.rt_High_Elf and not self.kinds.is_forest(self.terrain[index(last_wx, last_wy, last_wp)]):
                    return False
            site = self.fortresses[player]
            city = City(site.wx, site.wy, site.wp)
            city.race = race
            city.owner = player
            city.population = 4
            city.name = self._random_city_name(race)
            self.cities.append(city)
        return True

    def _random_city_name(self, race):
        """Random_City_Name_By_Race_NewGame()"""
        names = self.data.city_names[race]
        attempts = 0
        while True:
            attempts += 1
            choice = self.random(20) - 1
            for city in self.cities:
                if city.name.lower() == names[choice].lower():
                    if attempts < 200:
                        break
                    names = self.data.city_names[self.random(len(self.data.city_names)) - 1]
            else:
                return names[choice]

    def _generate_neutral_cities(self, wp):
        c, random = self.data.constants, self.random
        if wp == ARCANUS:
            races = (c.rt_Barbarian, c.rt_Gnoll, c.rt_Halfling, c.rt_High_Men, c.rt_High_Men, c.rt_Klackon,
                     c.rt_Lizardman, c.rt_Nomad, c.rt_Orc)
        else:
            races = (c.rt_Beastmen, c.rt_Dark_Elf, c.rt_Draconian, c.rt_Dwarf, c.rt_Troll)
        landmass_races = [0] + [races[random(len(races)) - 1] for _ in range(199)] + [0] * 56
        tries = 0
        for _ in range(15):
            while True:
                tries += 1
                wx = 3 + random(54)
                wy = 3 + random(34)
                if tries >= 1000:
                    return
                if self._is_neutral_site(wx, wy, wp):
                    break
            square = index(wx, wy, wp)
            roll = random(len(races)) - 1
            race = races[roll]
            if wp == ARCANUS and roll == 3 and self.kinds.is_forest(self.terrain[square]):
                race = c.rt_High_Elf
            if random(4) > 1:
                race = landmass_races[self.landmasses[square]]
            city = City(wx, wy, wp)
            city.race = race
            city.population = 1 + (DIFFICULTY + 1) // 3 + random(4)
            city.name = self._random_city_name(race)
            self.cities.append(city)

    def _is_neutral_site(self, wx, wy, wp):
        if self.terrain[index(wx, wy, wp)] == 0:
            return False
        return not (
            any(map_range(wx, wy, self.fortresses[itr].wx, self.fortresses[itr].wy) < 5 for itr in range(self.player_count))
            or any(city.wp == wp and wrapped_distance(wx, wy, city.wx, city.wy) < 4 for city in self.cities)
            or any(site.wp == wp and map_range(wx, wy, site.wx, site.wy) < 4 for site in self.nodes + self.lairs)
            or any(map_range(wx, wy, tower.wx, tower.wy) < 4 for tower in self.towers))

    # --- specials, roads, rivers ---

    def _generate_specials(self, wp):
        """Generate_Terrain_Specials(). Arcanus' last ones land on Myrror's first rows, which changes terrain there."""
        c, random, terrain, kinds = self.data.constants, self.random, self.terrain, self.kinds
        for square in range(wp * PLANE_SIZE, (wp + 1) * PLANE_SIZE):
            self.specials[square] = 0
        taken = {(site.wx, site.wy) for site in self.lairs + self.cities if site.wp == wp}
        taken |= {(tower.wx, tower.wy) for tower in self.towers}
        spacing = 4 if wp == ARCANUS else 3
        for row in range(0, HEIGHT, spacing):
            for column in range(0, WIDTH, spacing):
                wy = row + random(spacing * 2)
                wx = column + random(spacing * 2)
                square = index(wx, wy, wp)
                if self.specials[square] or (wx, wy) in taken:
                    continue
                if kinds.is_grassland(terrain[square]) or kinds.is_forest(terrain[square]) and random(2) == 1:
                    roll = random(7) - 1
                    terrain[square] = c.tt_Mountain1 if roll < 3 else c.tt_Hills1 if roll < 6 else c.tt_Swamp1
                if kinds.is_forest(terrain[square]):
                    self.specials[square] = SPECIAL_WILD_GAME
                elif kinds.is_mountain(terrain[square]):
                    self.specials[square] = MOUNTAIN_SPECIALS[self._ore_roll(wp, 18, 10) - 1]
                elif kinds.is_hills(terrain[square]):
                    self.specials[square] = HILLS_SPECIALS[self._ore_roll(wp, 18, 10) - 1]
                elif kinds.is_swamp(terrain[square]):
                    self.specials[square] = SPECIAL_NIGHTSHADE
                elif kinds.is_desert(terrain[square]):
                    self.specials[square] = DESERT_SPECIALS[self._ore_roll(wp, 9, 5) - 1]

    def _ore_roll(self, wp, arcanus_max, myrror_half):
        return self.random(arcanus_max) if wp == ARCANUS else myrror_half + self.random(myrror_half)

    def _generate_roads(self, wp):
        """Joins neutral cities on the same landmass that a straight land path connects."""
        flags = self.flags
        for square in range(wp * PLANE_SIZE, (wp + 1) * PLANE_SIZE):
            flags[square] = 0
        wx, wy = WIDTH, HEIGHT
        cities = [city for city in self.cities if city.wp == wp and city.owner == NEUTRAL_PLAYER]
        for itr, src in enumerate(cities):
            for dst in cities[itr + 1:]:
                if (self.landmasses[index(src.wx, src.wy, wp)] != self.landmasses[index(dst.wx, dst.wy, wp)]
                        or map_range(src.wx, src.wy, dst.wx, dst.wy) >= 11):
                    continue
                path = wrapped_path(src.wx, src.wy, dst.wx, dst.wy)[:-1]
                blocked = False
                for wx, wy in path:
                    if self.terrain[index(wx, wy, wp)] == 0:
                        blocked = True
                        break
                if not blocked:
                    for wx, wy in path:
                        flags[index(wx, wy, wp)] |= ROAD if wp == ARCANUS else ROAD | ENCHANTED_ROAD
        for city in self.cities:
            flags[index(city.wx, city.wy, city.wp)] |= ROAD
            if wp == MYRROR:
                flags[index(wx, wy, wp)] |= ENCHANTED_ROAD      # OGBUG: the last path square, not the city

    def _generate_river(self, wp):
        random, terrain, kinds = self.random, self.terrain, self.kinds

        def ocean_near(wx, wy):
            return any(kinds.is_ocean(terrain[index(wx + dx, wy + dy, wp)]) for dx, dy in STEPS)

        wx = 4 + random(WIDTH - 8)
        wy = 4 + random(HEIGHT - 8)
        nodes = {(node.wx, node.wy) for node in self.nodes if node.wp == wp}
        if self.specials[index(wx, wy, wp)]:
            return False
        if any(kinds.is_ocean(terrain[index(wx + dx, wy + dy, wp)]) for dx in (-1, 0, 1) for dy in (-1, 0, 1)):
            return False
        source = terrain[index(wx, wy, wp)]
        if kinds.is_mountain(source) or kinds.is_hills(source) or (wx, wy) in nodes or kinds.is_river(source):
            return False

        river = [(wx, wy)]
        downstream = random(4) - 1
        first_step = True
        attempts = 0
        reached_mouth = False
        while not reached_mouth:
            if random(2) > 1 or first_step:
                direction = downstream
            else:
                direction = random(4) - 1
                while direction == downstream ^ 2:
                    direction = random(4) - 1
            first_step = False
            wx, wy = river[-1][0] + STEPS[direction][0], river[-1][1] + STEPS[direction][1]
            attempts += 1
            if attempts > 30:
                return False
            square = index(wx, wy, wp)
            here = terrain[square]
            if (self.specials[square] or kinds.is_mountain(here) or kinds.is_hills(here) or (wx, wy) in nodes
                    or kinds.is_desert(here)):
                continue
            river.append((wx, wy))
            reached_mouth = kinds.is_river(here) or ocean_near(wx, wy)
            if len(river) > 28:
                return False
        if len(river) < 4:
            return False
        if any(kinds.is_bad_river_mouth(terrain[index(wx + dx, wy + dy, wp)]) for dx, dy in STEPS):
            return False
        for wx, wy in river:
            terrain[index(wx, wy, wp)] = self.data.constants.TT_RIVER_PLACEHOLDER
        return True

    # --- picture variants ---

    def _shuffle_terrain(self):
        c, random, terrain = self.data.constants, self.random, self.terrain
        variants = {
            c.tt_Grasslands1: (c.tt_Grasslands1, c.tt_Grasslands4, c.tt_Grasslands2, c.tt_Grasslands3),
            c.tt_Forest1: (c.tt_Forest1, c.tt_Forest2, c.tt_Forest3),
            c.tt_Desert1: (c.tt_Desert1, c.tt_Desert2, c.tt_Desert3, c.tt_Desert4),
            c.tt_Swamp1: (c.tt_Swamp1, c.tt_Swamp2, c.tt_Swamp3),
            c.tt_Tundra1: (c.tt_Tundra1, c.tt_Tundra1, c.tt_Tundra2),
        }
        for square in range(PLANES * PLANE_SIZE):
            choices = variants.get(terrain[square])
            if choices:
                terrain[square] = choices[random(len(choices)) - 1]

    def _animate_oceans(self):
        """The C loops run one row and one column too far, so some squares get a second roll."""
        c, terrain = self.data.constants, self.terrain
        for wp in range(PLANES):
            for wy in range(HEIGHT + 1):
                for wx in range(WIDTH + 1):
                    if terrain[index(wx, wy, wp)] == c.tt_Ocean and self.random(5) == 1:
                        terrain[index(wx, wy, wp)] = c.tt_OceanAnim
