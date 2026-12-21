"""
lbx_art.py — sprites, fonts and palettes from the LBX archives, drawn onto an indexed-color canvas.

Ported from MoX/src/FLIC_Draw.c (Draw, Draw_Picture, Remap_Draw) and MoX/src/Fonts.c (Print_Display,
Set_Font_Style, Create_Remap_Palette_), so what Mompedia shows is what the game draws.
"""
import os
import struct

from tools.asset_catalog.lbx import parse_flic, parse_lbx

TRANSPARENT = -1

FONT_COUNT = 8
FONT_GLYPHS = 96
FONT_HEIGHTS = 0x16A
FONT_SPACINGS = 0x17A
FONT_WIDTHS = 0x19A
FONT_OFFSETS = 0x49A

REMAP_COLORS = 0x1500       # in a FONTS.LBX palette entry: 24 records of r, g, b, percent
REMAP_BASE = 232            # pixel values from here up tint what is under them
REMAP_BLOCKS = 24
REMAP_THRESHOLD = 21

OUTLINE = ((1, 1), (0, 1), (1, 0), (-1, 0), (-1, -1), (0, -1), (1, -1), (-1, 1))


class Archives:
    """Loads LBX files on demand; file names are matched without regard to case."""

    def __init__(self, assets_dir):
        self.assets_dir = assets_dir
        self._paths = {name.upper(): os.path.join(assets_dir, name) for name in os.listdir(assets_dir)}
        self._files = {}
        self._sprites = {}

    def _file(self, name):
        name = name.upper()
        if name not in self._files:
            path = self._paths.get(name + ".LBX")
            if path is None:
                raise FileNotFoundError(f"{name}.LBX not found in {self.assets_dir}")
            with open(path, "rb") as f:
                data = f.read()
            entries = parse_lbx(data)
            if entries is None:
                raise ValueError(f"{path} is not a valid LBX archive")
            self._files[name] = (data, entries)
        return self._files[name]

    def entry(self, name, index):
        data, entries = self._file(name)
        _, _, start, length = entries[index]
        return data[start:start + length]

    def records(self, name, index):
        """Entry made of fixed-size records: u16 count, u16 size, then the records."""
        data = self.entry(name, index)
        count, size = struct.unpack_from("<HH", data, 0)
        return [data[4 + i * size:4 + (i + 1) * size] for i in range(count)]

    def sprite(self, name, index, frame=0):
        key = (name.upper(), index, frame)
        if key not in self._sprites:
            self._sprites[key] = Sprite(self.entry(name, index), frame)
        return self._sprites[key]


class Sprite:
    """One decoded frame. pixels is row-major; TRANSPARENT where the frame draws nothing."""

    def __init__(self, data, frame=0):
        header = parse_flic(data, 0, len(data))
        if header is None:
            raise ValueError("LBX entry is not a sprite")
        self.width = header["width"]
        self.height = header["height"]
        self.remap = bool(header["remap"])
        self.pixels = [TRANSPARENT] * (self.width * self.height)
        self.palette = self._read_palette(data) if header["has_palette"] else None
        frame = min(frame, header["frames"] - 1)
        for itr in range(frame if header["store"] else 0, frame + 1):
            offset = struct.unpack_from("<I", data, 0x12 + 4 * itr)[0]
            self._decode_frame(data, offset + 1)

    @staticmethod
    def _read_palette(data):
        header = struct.unpack_from("<H", data, 0x0E)[0]
        offset, start, count = struct.unpack_from("<HHH", data, header)
        return start, data[offset:offset + count * 3]

    def _decode_frame(self, data, pos):
        for x in range(self.width):
            packet_op = data[pos]
            pos += 1
            if packet_op == 0xFF:
                continue
            remaining = data[pos]
            pos += 1
            y = 0
            while remaining > 0:
                count, skip = data[pos], data[pos + 1]
                pos += 2
                y += skip
                remaining -= count + 2
                end = pos + count
                while pos < end:
                    value = data[pos]
                    pos += 1
                    repeat = 1
                    if packet_op == 0x80 and value >= 224:
                        repeat = value - 223
                        value = data[pos]
                        pos += 1
                    for _ in range(repeat):
                        if y < self.height:
                            self.pixels[y * self.width + x] = value
                        y += 1


class Fonts:
    def __init__(self, archives):
        self.data = archives.entry("FONTS", 0)

    def style(self, index, space_width=None):
        widths = list(self.data[FONT_WIDTHS + index * FONT_GLYPHS:FONT_WIDTHS + (index + 1) * FONT_GLYPHS])
        if space_width is not None:
            widths[0] = space_width
        offsets = struct.unpack_from(f"<{FONT_GLYPHS}H", self.data, FONT_OFFSETS + index * FONT_GLYPHS * 2)
        spacing = struct.unpack_from("<H", self.data, FONT_SPACINGS + index * 2)[0]
        return FontStyle(self.data, widths, offsets, spacing)


class FontStyle:
    def __init__(self, data, widths, offsets, spacing):
        self.data = data
        self.widths = widths
        self.offsets = offsets
        self.spacing = spacing

    def text_width(self, text):
        return sum(self.widths[ord(c) - 32] + self.spacing for c in text if 32 <= ord(c) <= 126)

    def glyph(self, char):
        """Yield (x, y, color_index) for each pixel of a glyph."""
        code = ord(char) - 32
        pos = self.offsets[code]
        x = y = 0
        while x < self.widths[code]:
            value = self.data[pos]
            pos += 1
            if value == 0x80:
                x += 1
                y = 0
            elif value & 0x80:
                y += value & 0x7F
            else:
                for _ in range(value >> 4):
                    yield x, y, value & 0x0F
                    y += 1


class Canvas:
    """Indexed-color surface with the game's live palette; pictures that carry a palette change it."""

    _remap_cache = {}

    def __init__(self, width, height, archives):
        self.width = width
        self.height = height
        self.pixels = bytearray(width * height)
        entry = archives.entry("FONTS", 2)
        self.palette = bytearray(entry[:768])
        self.remap_colors = entry[REMAP_COLORS:REMAP_COLORS + REMAP_BLOCKS * 4]

    def load_palette(self, sprite):
        if sprite.palette is not None:
            start, colors = sprite.palette
            self.palette[start * 3:start * 3 + len(colors)] = colors

    def draw(self, x, y, sprite, glass=False, recolor=None):
        """
        Draw(), or Draw_Picture() with remapping on when glass is set.
        recolor maps a palette index to its replacement (e.g. the banner colors).
        """
        self.load_palette(sprite)
        remap_from = 256
        if glass:
            remap_from = REMAP_BASE + 1
        elif sprite.remap:
            remap_from = REMAP_BASE
        for row in range(sprite.height):
            dst_y = y + row
            if not 0 <= dst_y < self.height:
                continue
            src = row * sprite.width
            for col in range(sprite.width):
                value = sprite.pixels[src + col]
                dst_x = x + col
                if value == TRANSPARENT or not 0 <= dst_x < self.width:
                    continue
                if recolor is not None:
                    value = recolor.get(value, value)
                if glass and value == 0:
                    continue
                pos = dst_y * self.width + dst_x
                if value >= remap_from:
                    value = self._remap_table(value - REMAP_BASE)[self.pixels[pos]]
                self.pixels[pos] = value

    def print(self, x, y, text, font, colors, outline=None):
        """Returns the x just past the text. outline is a palette index, or None."""
        if outline is not None:
            for dx, dy in OUTLINE:
                self._print(x + dx, y + dy, text, font, lambda index: outline if index else None)
        return self._print(x, y, text, font, lambda index: colors[index])

    def _print(self, x, y, text, font, color_of):
        for char in text:
            if not 32 <= ord(char) <= 126:
                continue
            for gx, gy, index in font.glyph(char):
                color = color_of(index)
                px, py = x + gx, y + gy
                if color is not None and 0 <= px < self.width and 0 <= py < self.height:
                    self.pixels[py * self.width + px] = color
            x += font.widths[ord(char) - 32] + font.spacing
        return x

    def _remap_table(self, block):
        key = (block, bytes(self.palette))
        if key not in self._remap_cache:
            self._remap_cache[key] = self._build_remap_table(block)
        return self._remap_cache[key]

    def _build_remap_table(self, block):
        # block 0 is always 50% black (Calculate_Remap_Colors)
        red, green, blue, percent = (0, 0, 0, 50) if block == 0 else self.remap_colors[block * 4:block * 4 + 4]
        tint_scale = ((percent << 8) // 100) & 0xFF
        base_scale = (((100 - percent) << 8) // 100) & 0xFF
        tint = [(c * tint_scale) >> 8 for c in (red, green, blue)]
        table = bytearray(256)
        for index in range(256):
            base = self.palette[index * 3:index * 3 + 3]
            table[index] = self._closest_color([((c * base_scale) >> 8) + t for c, t in zip(base, tint)])
        return table

    def _closest_color(self, rgb):
        best, best_distance = 0, 10000
        for index in range(256):
            deltas = [abs(self.palette[index * 3 + i] - rgb[i]) for i in range(3)]
            if max(deltas) >= REMAP_THRESHOLD:
                continue
            distance = sum(d * d for d in deltas)
            if distance < best_distance:
                best, best_distance = index, distance
        return best

    def to_rgb(self):
        colors = [bytes((c << 2) & 0xFF for c in self.palette[i * 3:i * 3 + 3]) for i in range(256)]
        return b"".join([colors[p] for p in self.pixels])

    def to_ppm(self):
        return b"P6 %d %d 255\n" % (self.width, self.height) + self.to_rgb()
