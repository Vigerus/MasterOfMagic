"""
overrun.py — the memory around the C code's map arrays, which it reads by mistake near the map's south edge.

World_Data (MoM/src/ALLOC.c) holds, each block after a 16-byte header: map squares, two connectivity grids,
landmasses, specials, flags. Memory not yet used is filled with 0xCC (MoX/src/Allocate_Pool.c).
"""
import struct

from .grid import MAP_SIZE, PLANE_SIZE, PLANES, OVERRUN

MAP_END = PLANES * PLANE_SIZE
MAP_PARAGRAPHS = 602
GRID_PARAGRAPHS = 14
BYTE_MAP_PARAGRAPHS = 302
UNUSED = b"\xCC"
SLACK = UNUSED * 32         # every map block is two paragraphs longer than its array


def _header(paragraphs):
    """Allocate_Next_Block()"""
    return struct.pack("<8H", 0xCCCC, 0xCCCC, 0x12FA, 0x4ECF, paragraphs, 1, 0xCCCC, 0xCCCC)


def _put(squares, after, before):
    squares[MAP_END:MAP_END + OVERRUN] = after[:OVERRUN]
    squares[MAP_SIZE - len(before):] = before


def surround_terrain(terrain, landmasses):
    grid = _header(GRID_PARAGRAPHS) + UNUSED * GRID_PARAGRAPHS * 16
    after = SLACK + grid + grid + _header(BYTE_MAP_PARAGRAPHS) + bytes(landmasses[:PLANE_SIZE])
    before = _header(MAP_PARAGRAPHS)
    _put(terrain, struct.unpack(f"<{len(after) // 2}h", after), struct.unpack("<8h", before))


def surround_specials(specials):
    # Arcanus' last specials land on Myrror's first rows, which are not cleared until Myrror's turn
    specials[PLANE_SIZE:MAP_END] = UNUSED * PLANE_SIZE
    header = _header(BYTE_MAP_PARAGRAPHS)
    _put(specials, SLACK + header + bytes(PLANE_SIZE), SLACK + header)
