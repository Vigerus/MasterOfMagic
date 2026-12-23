"""world_view.py — draws one plane of a world like the game's own map (MoM/src/MainScr_Maps.c)."""
from tools.mompedia.lbx_art import Canvas

from .grid import HEIGHT, WIDTH, index
from .worldgen import ENCHANTED_ROAD, NEUTRAL_PLAYER, ROAD

SQUARE_WIDTH = 20
SQUARE_HEIGHT = 18
MAP_WIDTH = WIDTH * SQUARE_WIDTH
MAP_HEIGHT = HEIGHT * SQUARE_HEIGHT

TERRAIN_COUNT = 762
PICTURE_SIZE = 384
PICTURE_HEADER = 16

# MAPBACK.LBX entries
CITY_PICTURE = 21           # without a wall
ROAD_PICTURE = 45           # then one for each direction, from north clockwise
ENCHANTED_ROAD_PICTURE = 54
TOWER_PICTURE = 69
LAIR_PICTURES = {4: 71, 5: 74, 6: 72, 7: 73, 8: 71, 9: 74, 10: 75}      # by lair type
MINERAL_PICTURE = 77
WILD_GAME_PICTURE = 92
NIGHTSHADE_PICTURE = 91

CITY_OFFSET = -6
BANNER_COLORS = range(214, 219)     # in the city pictures; replaced by the owner's
NEUTRAL_BANNER_COLOR = 51

DIRECTIONS = ((0, -1), (1, -1), (1, 0), (1, 1), (0, 1), (-1, 1), (-1, 0), (-1, -1))


class WorldView:
    def __init__(self, data):
        self.data = data
        self.archives = data.archives
        self._pictures = self.archives.entry("TERRAIN", 0)
        self._picture_index = self.archives.entry("TERRAIN", 1)
        self._rows = {}

    def draw(self, world, wp):
        canvas = Canvas(MAP_WIDTH, MAP_HEIGHT, self.archives)
        for wy in range(HEIGHT):
            for wx in range(WIDTH):
                rows = self._terrain_rows(world.terrain[index(wx, wy, wp)] + TERRAIN_COUNT * wp)
                pos = wy * SQUARE_HEIGHT * MAP_WIDTH + wx * SQUARE_WIDTH
                for row in rows:
                    canvas.pixels[pos:pos + SQUARE_WIDTH] = row
                    pos += MAP_WIDTH

        cities = [city for city in world.cities if city.wp == wp]
        city_squares = {(city.wx, city.wy) for city in cities}
        for wy in range(HEIGHT):
            for wx in range(WIDTH):
                if (wx, wy) not in city_squares:
                    self._draw_special(canvas, wx, wy, world.specials[index(wx, wy, wp)])
                self._draw_roads(canvas, world, wx, wy, wp)
        for lair in world.lairs:
            if lair.wp == wp and lair.type in LAIR_PICTURES:
                self._draw_picture(canvas, lair.wx, lair.wy, LAIR_PICTURES[lair.type])
        for tower in world.towers:
            self._draw_picture(canvas, tower.wx, tower.wy, TOWER_PICTURE)
        for city in cities:
            self._draw_city(canvas, world, city)
        return canvas

    def _terrain_rows(self, number):
        """TERRAIN.LBX keeps pictures by column, in 16 KB banks of the game's expanded memory."""
        if number not in self._rows:
            bank, slot = self._picture_index[number * 2] & 0x7F, self._picture_index[number * 2 + 1]
            if bank == 0:
                offset = 0xC0 + (slot - 2) * PICTURE_SIZE
            else:
                offset = bank * 0x4000 + slot * PICTURE_SIZE - 0xC0 - PICTURE_SIZE
            offset += PICTURE_HEADER
            pixels = self._pictures[offset:offset + SQUARE_WIDTH * SQUARE_HEIGHT]
            self._rows[number] = [pixels[row::SQUARE_HEIGHT] for row in range(SQUARE_HEIGHT)]
        return self._rows[number]

    def _draw_picture(self, canvas, wx, wy, entry, frame=0, offset=0, recolor=None):
        sprite = self.archives.sprite("MAPBACK", entry, frame)
        canvas.draw(wx * SQUARE_WIDTH + offset, wy * SQUARE_HEIGHT + offset, sprite, recolor=recolor)

    def _draw_special(self, canvas, wx, wy, special):
        if special & 0x0F:
            self._draw_picture(canvas, wx, wy, MINERAL_PICTURE + (special & 0x0F))
        elif special & 0x40:
            self._draw_picture(canvas, wx, wy, WILD_GAME_PICTURE)
        elif special & 0x80:
            self._draw_picture(canvas, wx, wy, NIGHTSHADE_PICTURE)

    def _draw_roads(self, canvas, world, wx, wy, wp):
        flags = world.flags[index(wx, wy, wp)]
        if not flags & ROAD:
            return
        first = ENCHANTED_ROAD_PICTURE if flags & ENCHANTED_ROAD else ROAD_PICTURE
        for direction, (dx, dy) in enumerate(DIRECTIONS, 1):
            if 0 <= wy + dy < HEIGHT and world.flags[index((wx + dx) % WIDTH, wy + dy, wp)] & ROAD:
                self._draw_picture(canvas, wx, wy, first + direction)

    def _draw_city(self, canvas, world, city):
        if city.owner == NEUTRAL_PLAYER:
            colors = [NEUTRAL_BANNER_COLOR + shade for shade in range(5)]
        else:
            colors = [color - 1 for color in self.data.city_banner_colors[world.wizards[city.owner].banner]]
        frame = min((city.population - 1) // 4, 4)
        self._draw_picture(canvas, city.wx, city.wy, CITY_PICTURE, frame, CITY_OFFSET, dict(zip(BANNER_COLORS, colors)))
