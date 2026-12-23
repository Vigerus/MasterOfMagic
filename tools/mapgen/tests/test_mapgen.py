"""test_mapgen.py — makes worlds the C game also made, compares them, and draws both planes; no window needed."""
import os
import struct
import zlib

from ..game_data import GameData
from ..grid import PLANE_SIZE, PLANES
from ..world_view import MAP_HEIGHT, MAP_WIDTH, WorldView
from ..worldgen import LARGE, MEDIUM, NORMAL, POWERFUL, SMALL, WEAK, World

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "..")

# (seed, land size, magic, players): checksum of the world ReMoM saved right after New Game with --seed1
C_WORLDS = {
    (12345, LARGE, NORMAL, 5): 0x5231BC58,
    (1000, SMALL, WEAK, 2): 0x0429976A,
    (56433, SMALL, NORMAL, 5): 0xD725D087,
    (72271, SMALL, POWERFUL, 3): 0x69518F22,
    (111866, MEDIUM, WEAK, 4): 0xABB8771A,
    (127704, MEDIUM, NORMAL, 2): 0xE0F3D267,
    (167299, MEDIUM, POWERFUL, 3): 0xD8F8D648,
    (198975, LARGE, WEAK, 3): 0xF6DF2D06,
    (278165, LARGE, POWERFUL, 5): 0xFD321ACB,
}


def checksum(world):
    size = PLANES * PLANE_SIZE
    data = struct.pack(f"<{size}H", *world.terrain[:size]) + bytes(world.specials[:size]) + bytes(world.flags[:size])
    for node in world.nodes:
        data += bytes((node.wx, node.wy, node.wp, node.power, node.type))
    for lair in world.lairs:
        unit, count = lair.guards[0] if lair.guards else (0, 0)
        data += bytes((lair.wx, lair.wy, lair.wp, lair.type, unit, count))
    for city in world.cities:
        data += bytes((city.wx, city.wy, city.wp, city.race, city.owner, city.population))
    return zlib.crc32(data)


def main():
    data = GameData(ROOT, os.path.join(ROOT, "assets"))
    for settings, expected in C_WORLDS.items():
        assert checksum(World(data, *settings)) == expected, f"not the world the C game makes: {settings}"

    world = World(data, 12345, LARGE, NORMAL, 5)
    assert [city.name for city in world.cities[1:5]] == ["Trier", "Isseme", "Nightwath", "Avalon"]     # assert_worldgen.txt
    view = WorldView(data)
    for wp in range(PLANES):
        assert len(view.draw(world, wp).to_rgb()) == MAP_WIDTH * MAP_HEIGHT * 3
    print(f"ok: {len(C_WORLDS)} worlds match the C game")


if __name__ == "__main__":
    main()
