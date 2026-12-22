#!/usr/bin/env python3
"""
remomart.py -- put new graphics into assets/REMOMART.LBX, ReMoM's own art archive.

  python3 tools/remomart.py list
  python3 tools/remomart.py add PRODPANL art/remomart/production_panel.png --own-colors 244-255 --desc "production panel"
  python3 tools/remomart.py replace PRODPANL art/remomart/production_panel.png --own-colors 244-255
  python3 tools/remomart.py extract PRODPANL out.png
  python3 tools/remomart.py palette palette.png

'add' appends, so existing entry numbers never change; 'replace' keeps the entry's number.  Give several PNGs of the same
size for a multi-frame picture (a button is: normal, pressed).  Use --lbx FILE to work on another archive.

Colors:
  - an indexed (palette) PNG is stored index for index, so index N is game color N.  'palette' writes a PNG with the
    game palette to start from.
  - an RGB/RGBA PNG is matched to the nearest game color.
  - --own-colors FIRST-LAST stores those colors of an indexed PNG in the picture; drawing it loads them for the whole screen.
Transparent pixels (alpha < 128) are not drawn.

In the game:  LBX_Reload_Next(remomart_lbx_file, ENTRY, g_graphics_cache_seg), then Draw(x, y, seg).

Needs Pillow (pip install pillow).
"""

import argparse
import os
import struct
import sys

try:
    from PIL import Image
except ImportError:
    sys.exit("remomart: Pillow is missing, run: python3 -m pip install pillow")

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEFAULT_LBX = os.path.join(ROOT, "assets", "REMOMART.LBX")
FONTS_LBX = os.path.join(ROOT, "assets", "FONTS.LBX")

LBX_MAGIC = 0xFEAD
LBX_HEADER_SIZE = 512
LBX_NAME_SIZE = 32
MAX_ENTRIES = (LBX_HEADER_SIZE - 8) // 4 - 1  # the game reads only the 512-byte header

FLIC_HEADER_SIZE = 18
SCREEN_WIDTH, SCREEN_HEIGHT = 320, 200
TRANSPARENT = -1


class ArtError(Exception):
    pass


# ---- LBX container ----------------------------------------------------------

def read_lbx(path):
    """Return [(name, description, data)]."""
    with open(path, "rb") as f:
        raw = f.read()
    if len(raw) < LBX_HEADER_SIZE:
        raise ArtError(f"{path}: not an LBX file")
    count, magic = struct.unpack_from("<HH", raw, 0)
    if magic != LBX_MAGIC:
        raise ArtError(f"{path}: not an LBX file")
    offsets = struct.unpack_from(f"<{count + 1}I", raw, 8)
    entries = []
    for i in range(count):
        record = raw[LBX_HEADER_SIZE + i * LBX_NAME_SIZE:][:LBX_NAME_SIZE]
        name = record[:9].split(b"\0")[0].decode("ascii", "replace")
        desc = record[9:].split(b"\0")[0].decode("ascii", "replace")
        entries.append((name, desc, raw[offsets[i]:offsets[i + 1]]))
    return entries


def write_lbx(path, entries):
    if len(entries) > MAX_ENTRIES:
        raise ArtError(f"an LBX holds at most {MAX_ENTRIES} entries")
    offsets = [LBX_HEADER_SIZE + LBX_NAME_SIZE * len(entries)]
    for _, _, data in entries:
        offsets.append(offsets[-1] + len(data))
    out = struct.pack("<HHI", len(entries), LBX_MAGIC, 0) + struct.pack(f"<{len(offsets)}I", *offsets)
    out = out.ljust(LBX_HEADER_SIZE, b"\0")
    for name, desc, _ in entries:
        out += name.encode("ascii").ljust(9, b"\0") + desc.encode("ascii").ljust(LBX_NAME_SIZE - 9, b"\0")
    out += b"".join(data for _, _, data in entries)
    temp_path = path + ".new"
    with open(temp_path, "wb") as f:
        f.write(out)
    os.replace(temp_path, path)


def find_entry(entries, key):
    for i, (name, _, _) in enumerate(entries):
        if name.upper() == key.upper():
            return i
    if key.isdigit() and int(key) < len(entries):
        return int(key)
    raise ArtError(f"no entry '{key}'")


# ---- FLIC pictures ----------------------------------------------------------

def encode_column(column):
    runs = []
    y = 0
    drawn_to = 0
    while y < len(column):
        if column[y] == TRANSPARENT:
            y += 1
            continue
        start = y
        while y < len(column) and column[y] != TRANSPARENT:
            y += 1
        runs.append(bytes([y - start, start - drawn_to]) + bytes(column[start:y]))
        drawn_to = y
    if not runs:
        return b"\xff"
    body = b"".join(runs)
    if len(body) > 255:
        raise ArtError("a column has too many separate pieces, simplify its transparency")
    return bytes([0, len(body)]) + body


def encode_flic(frames, own_colors=None):
    """frames: lists of columns.  own_colors: (first index, [(r, g, b), ...])."""
    width, height = len(frames[0]), len(frames[0][0])
    # 1: each frame is drawn onto a cleared picture
    blobs = [b"\x01" + b"".join(encode_column(column) for column in frame) for frame in frames]
    palette = b""
    palette_offset = 0
    pos = FLIC_HEADER_SIZE + 4 * (len(frames) + 1)
    if own_colors:
        first, colors = own_colors
        palette_offset = pos
        palette = struct.pack("<4H", pos + 8, first, len(colors), 0)
        palette += bytes(c >> 2 for color in colors for c in color)
        pos += len(palette)
    offsets = [pos]
    for blob in blobs:
        offsets.append(offsets[-1] + len(blob))
    loop_frame = len(frames) - 1
    header = struct.pack("<5hBBHhBB", width, height, 0, len(frames), loop_frame, 0, 0, 0, palette_offset, 1, 0)
    return header + struct.pack(f"<{len(offsets)}I", *offsets) + palette + b"".join(blobs)


def flic_info(data):
    if len(data) < FLIC_HEADER_SIZE:
        raise ArtError("not a picture")
    width, height, _, frame_count = struct.unpack_from("<4h", data, 0)
    if not (0 < width <= SCREEN_WIDTH and 0 < height <= SCREEN_HEIGHT and frame_count > 0):
        raise ArtError("not a picture")
    return width, height, frame_count


def flic_own_colors(data):
    palette_offset = struct.unpack_from("<h", data, 14)[0]
    if palette_offset == 0:
        return None
    start, first, count = struct.unpack_from("<3H", data, palette_offset)
    raw = data[start:start + count * 3]
    return first, [tuple(c << 2 for c in raw[i:i + 3]) for i in range(0, len(raw), 3)]


def decode_frame(data, frame_index):
    width, height, _ = flic_info(data)
    columns = [[TRANSPARENT] * height for _ in range(width)]
    first_frame = frame_index if data[16] else 0
    for frame in range(first_frame, frame_index + 1):
        pos = struct.unpack_from("<I", data, FLIC_HEADER_SIZE + 4 * frame)[0] + 1
        for column in columns:
            op = data[pos]
            pos += 1
            if op == 0xFF:
                continue
            end = pos + 1 + data[pos]
            pos += 1
            y = 0
            while pos < end:
                count, skip = data[pos], data[pos + 1]
                pos += 2
                y += skip
                run_end = pos + count
                while pos < run_end:
                    value, repeat = data[pos], 1
                    pos += 1
                    if op == 0x80 and value >= 224:
                        value, repeat = data[pos], value - 223
                        pos += 1
                    column[y:y + repeat] = [value] * repeat
                    y += repeat
    return columns


# ---- PNG --------------------------------------------------------------------

def game_palette():
    if not os.path.exists(FONTS_LBX):
        raise ArtError("the game palette is in assets/FONTS.LBX, which is missing; use an indexed PNG")
    raw = read_lbx(FONTS_LBX)[2][2][:768]
    return [tuple(c << 2 for c in raw[i:i + 3]) for i in range(0, 768, 3)]


def png_colors(image):
    raw = image.getpalette()
    colors = [tuple(raw[i:i + 3]) for i in range(0, len(raw), 3)]
    return colors + [(0, 0, 0)] * (256 - len(colors))


def load_png(path):
    """Return (columns, the PNG's colors or None)."""
    image = Image.open(path)
    width, height = image.size
    if width > SCREEN_WIDTH or height > SCREEN_HEIGHT:
        raise ArtError(f"{path}: {width}x{height} is larger than the {SCREEN_WIDTH}x{SCREEN_HEIGHT} screen")
    alpha = image.convert("RGBA").getchannel("A").load()
    colors = None
    if image.mode == "P":
        colors = png_colors(image)
        pixels = image.load()
        color_at = lambda x, y: pixels[x, y]
    else:
        palette = game_palette()
        rgb = image.convert("RGB").load()
        nearest = {}

        def color_at(x, y):
            want = rgb[x, y]
            if want not in nearest:
                # 0 means transparent to several drawing functions
                nearest[want] = min(range(1, 256), key=lambda i: sum((a - b) ** 2 for a, b in zip(palette[i], want)))
            return nearest[want]
    columns = [[color_at(x, y) if alpha[x, y] >= 128 else TRANSPARENT for y in range(height)] for x in range(width)]
    return columns, colors


def build_picture(paths, own_range):
    loaded = [load_png(path) for path in paths]
    frames = [columns for columns, _ in loaded]
    if len({(len(frame), len(frame[0])) for frame in frames}) != 1:
        raise ArtError("all frames must have the same size")
    own_colors = None
    if own_range:
        colors = loaded[0][1]
        if colors is None:
            raise ArtError("--own-colors needs an indexed PNG")
        first, last = own_range
        own_colors = (first, colors[first:last + 1])
    data = encode_flic(frames, own_colors)
    if [decode_frame(data, i) for i in range(len(frames))] != frames:
        raise ArtError("internal error: the encoded picture does not decode to the PNG")
    return data


# ---- commands ---------------------------------------------------------------

def color_range(text):
    try:
        first, last = (int(part) for part in text.split("-"))
    except ValueError:
        raise argparse.ArgumentTypeError("expected FIRST-LAST, for example 244-255")
    if not 0 <= first <= last <= 255:
        raise argparse.ArgumentTypeError("colors go from 0 to 255")
    return first, last


def check_text(text, limit, what):
    if not text.isascii() or not text.isprintable() or len(text) > limit:
        raise ArtError(f"{what} must be plain ASCII, at most {limit} characters")


def describe(index, entry):
    name, desc, data = entry
    try:
        width, height, frame_count = flic_info(data)
        own = flic_own_colors(data)
        size = f"{width}x{height}, {frame_count} frame{'s' if frame_count > 1 else ''}"
        size += f", own colors {own[0]}-{own[0] + len(own[1]) - 1}" if own else ""
    except ArtError:
        size = f"{len(data)} bytes, not a picture"
    return f"{index:3}  {name:<8}  {size}  {desc}".rstrip()


def cmd_list(args):
    for i, entry in enumerate(read_lbx(args.lbx)):
        print(describe(i, entry))


def cmd_add(args):
    entries = read_lbx(args.lbx) if os.path.exists(args.lbx) else []
    name = args.name.upper()
    check_text(name, 8, "a name")
    check_text(args.desc, 22, "a description")
    if not name or name.isdigit():
        raise ArtError("a name needs at least one letter")
    if any(name == entry[0].upper() for entry in entries):
        raise ArtError(f"'{name}' already exists, use replace")
    entries.append((name, args.desc, build_picture(args.png, args.own_colors)))
    write_lbx(args.lbx, entries)
    print(describe(len(entries) - 1, entries[-1]))


def cmd_replace(args):
    entries = read_lbx(args.lbx)
    index = find_entry(entries, args.name)
    name, desc, _ = entries[index]
    if args.desc is not None:
        check_text(args.desc, 22, "a description")
        desc = args.desc
    entries[index] = (name, desc, build_picture(args.png, args.own_colors))
    write_lbx(args.lbx, entries)
    print(describe(index, entries[index]))


def cmd_extract(args):
    entries = read_lbx(args.lbx)
    data = entries[find_entry(entries, args.name)][2]
    width, height, frame_count = flic_info(data)
    if args.frame >= frame_count:
        raise ArtError(f"the picture has {frame_count} frame(s)")
    colors = game_palette()
    own = flic_own_colors(data)
    if own:
        colors[own[0]:own[0] + len(own[1])] = own[1]
    columns = decode_frame(data, args.frame)
    image = Image.new("P", (width, height))
    image.putpalette([c for color in colors for c in color])
    used = {value for column in columns for value in column}
    options = {}
    clear = 0
    if TRANSPARENT in used:
        clear = next((i for i in range(256) if i not in used), None)
        if clear is None:
            raise ArtError("no free color left to mark transparency")
        options["transparency"] = clear
    pixels = image.load()
    for x, column in enumerate(columns):
        for y, value in enumerate(column):
            pixels[x, y] = clear if value == TRANSPARENT else value
    image.save(args.png, **options)


def cmd_palette(args):
    image = Image.new("P", (16, 16))
    image.putpalette([c for color in game_palette() for c in color])
    image.putdata(range(256))
    image.save(args.png)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--lbx", default=DEFAULT_LBX, help="archive to work on (default: assets/REMOMART.LBX)")
    commands = parser.add_subparsers(dest="command", required=True)

    commands.add_parser("list", help="show the entries").set_defaults(run=cmd_list)
    for command, run, text in (("add", cmd_add, "append a new entry"), ("replace", cmd_replace, "swap an entry's art")):
        sub = commands.add_parser(command, help=text)
        sub.add_argument("name", help="entry name, at most 8 characters")
        sub.add_argument("png", nargs="+", help="one PNG per frame")
        sub.add_argument("--own-colors", type=color_range, metavar="FIRST-LAST", help="store these colors in the picture")
        sub.add_argument("--desc", default="" if command == "add" else None, help="short description")
        sub.set_defaults(run=run)
    sub = commands.add_parser("extract", help="save an entry as an indexed PNG")
    sub.add_argument("name", help="entry name or number")
    sub.add_argument("png")
    sub.add_argument("--frame", type=int, default=0)
    sub.set_defaults(run=cmd_extract)
    sub = commands.add_parser("palette", help="save the game palette as a PNG")
    sub.add_argument("png")
    sub.set_defaults(run=cmd_palette)

    args = parser.parse_args()
    try:
        args.run(args)
    except (ArtError, OSError) as error:
        sys.exit(f"remomart: {error}")


if __name__ == "__main__":
    main()
