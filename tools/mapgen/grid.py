"""grid.py — map layout and distances (MoX/src/MOM_DEF.h, MoX/src/special.c)."""
WIDTH = 60
HEIGHT = 40
PLANES = 2
PLANE_SIZE = WIDTH * HEIGHT
ARCANUS, MYRROR = 0, 1

# The C code also reads and writes past both ends of its map arrays. What lies there decides some rolls, so the lists
# carry it along: up to 6 rows after the map, and one row before it (a negative index reaches the end of the list).
OVERRUN = 6 * WIDTH + 64
MAP_SIZE = PLANES * PLANE_SIZE + OVERRUN + WIDTH


def index(wx, wy, wp):
    """Not clamped: like the C arrays, x = 60 is the next row and Arcanus' row 40 is Myrror's row 0."""
    return wp * PLANE_SIZE + wy * WIDTH + wx


def map_range(x1, y1, x2, y2):
    """Range()"""
    delta_x, delta_y = abs(x2 - x1), abs(y2 - y1)
    return delta_x + delta_y // 2 if delta_x > delta_y else delta_y + delta_x // 2


def wrapped_distance(x1, y1, x2, y2):
    """Delta_XY_With_Wrap()"""
    delta_x = abs(x2 - x1)
    return max(min(delta_x, WIDTH - delta_x), abs(y2 - y1))


def wrapped_path(x1, y1, x2, y2):
    """Path_Wrap(): the squares after the first, up to and including the last"""
    if abs(WIDTH - x2 + x1) < abs(x2 - x1):
        x2 -= WIDTH
    if abs(WIDTH - x1 + x2) < abs(x2 - x1):
        x2 += WIDTH
    delta_x, delta_y = abs(x2 - x1), abs(y2 - y1)
    sign_x = -1 if x2 < x1 else 1
    sign_y = -1 if y2 < y1 else 1
    length = max(delta_x, delta_y)
    path = []
    x, y = x1, y1
    remainder = 0x8000
    for _ in range(length):
        if delta_x == delta_y:
            x += sign_x
            y += sign_y
        else:
            remainder += (min(delta_x, delta_y) << 16) // length
            step = remainder >= 0x10000
            remainder &= 0xFFFF
            if delta_x < delta_y:
                y += sign_y
                x += sign_x * step
            else:
                x += sign_x
                y += sign_y * step
        path.append((x % WIDTH, y))
    return path
