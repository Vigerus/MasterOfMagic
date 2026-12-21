"""
unit_panel.py — draws the unit window; layout ported from Thing_View_Draw() (MoM/src/UnitStat.c), 'Production Screen' view.

What differs from the game: heroes get their portrait and "Name / The Title", every special is listed (the panel
grows instead of paging), Cost is the full cost only, and stats beyond the 20 icons that fit are also given as a number.
"""
from .lbx_art import Canvas, Fonts

PANEL_WIDTH = 172
LEFT = 4                    # UV_x_start_offset on the Production Screen
NAME_X = LEFT + 51
ICON_X = LEFT + 49
ROW_LENGTH = 10

SPECIALS_Y = 108
SPECIAL_HEIGHT = 17
MIN_SPECIALS = 4

# rows of UNITVIEW.LBX,0 (the panel background)
BODY_TOP = 104
BODY_BOTTOM = 172
BORDER_TOP = 195
BORDER_BOTTOM = 200

TITLE_COLORS = (197, 14, 255, 80, 255) + (0,) * 11
SMALL_COLORS = (197, 255) + (0,) * 14
SPECIAL_COLORS = (197, 255, 80, 255) + (0,) * 12
OUTLINE_COLOR = 251

BANNER_REMAP_BASE = 214
BANNER = 2                  # purple, in COL_Banners[] order
INVISIBLE_COLOR = 233       # Replace_Color_All() with a see-through color

ICON_MELEE, ICON_MAGIC, ICON_BOW, ICON_ROCK = 0, 1, 5, 6
ICON_ARMOR, ICON_HITS, ICON_WALK, ICON_FLY, ICON_SWIM, ICON_RESIST = 9, 10, 11, 12, 13, 14
RANGED_BOW = 20

FOOD, GOLD, MANA = 0, 2, 3  # offsets of the CITYICON / CITYICO3 pictures in BACKGRND.LBX

FIGURE_POSITIONS = {        # Unit_Figure_Position()
    1: ((1, 8),),
    2: ((-8, 9), (8, 9)),
    3: ((0, 4), (-7, 10), (8, 10)),
    4: ((1, 3), (-9, 8), (11, 8), (1, 13)),
    5: ((1, 3), (-9, 8), (1, 8), (9, 8), (1, 14)),
    6: ((1, 3), (4, 7), (-10, 8), (10, 10), (-3, 11), (1, 15)),
    7: ((1, 3), (6, 6), (-9, 8), (1, 8), (10, 8), (-3, 11), (1, 14)),
    8: ((1, 3), (6, 6), (-2, 7), (-10, 8), (10, 8), (3, 9), (-5, 11), (1, 14)),
}
HYDRA = 163                 # its figure count is its number of heads


class UnitPanel:
    def __init__(self, archives, database):
        self.archives = archives
        self.database = database
        fonts = Fonts(archives)
        self.small_font = fonts.style(1)
        self.special_font = fonts.style(2, space_width=1)
        self.title_font = fonts.style(4)
        self._background_rows = self._read_background()

    def _read_background(self):
        sprite = self.archives.sprite("UNITVIEW", 0)
        return [bytes(sprite.pixels[y * sprite.width:(y + 1) * sprite.width]) for y in range(sprite.height)]

    def _new_canvas(self, body_height):
        source = self._background_rows
        rows = source[:BODY_TOP]
        body = source[BODY_TOP:BODY_BOTTOM]
        rows = rows + [body[y % len(body)] for y in range(body_height)] + source[BORDER_TOP:BORDER_BOTTOM]
        canvas = Canvas(PANEL_WIDTH, len(rows), self.archives)
        canvas.load_palette(self.archives.sprite("UNITVIEW", 0))
        canvas.pixels[:] = b"".join(rows)
        return canvas

    def draw(self, unit):
        canvas = self._new_canvas(self._body_height(unit))
        if unit.is_hero:
            self._draw_hero_heading(canvas, unit)
        else:
            self._draw_unit_heading(canvas, unit)
        self._draw_costs(canvas, unit)
        self._draw_stats(canvas, unit)
        self._draw_specials(canvas, unit)
        return canvas

    @staticmethod
    def _body_height(unit):
        return SPECIALS_Y - BODY_TOP + max(len(unit.specials), MIN_SPECIALS) * SPECIAL_HEIGHT

    def max_height(self):
        return BODY_TOP + max(map(self._body_height, self.database.units)) + BORDER_BOTTOM - BORDER_TOP

    def draw_figure(self, unit, width=28, height=30):
        """The bare map figure, for the unit list."""
        canvas = Canvas(width, height, self.archives)
        canvas.load_palette(self.archives.sprite("UNITVIEW", 0))
        canvas.pixels[:] = bytes([OUTLINE_COLOR]) * len(canvas.pixels)
        self._draw_figure(canvas, 0, 0, unit)
        return canvas

    def _title(self, canvas, x, y, text):
        return canvas.print(x, y, text, self.title_font, TITLE_COLORS, OUTLINE_COLOR)

    def _small(self, canvas, x, y, text):
        return canvas.print(x, y, text, self.small_font, SMALL_COLORS, OUTLINE_COLOR)

    def _draw_figure(self, canvas, x, y, unit):
        file_number = unit.index // 15 + 1
        archive = f"FIGURE{file_number}" if file_number >= 10 else f"FIGURES{file_number}"
        sprite = self.archives.sprite(archive, unit.index % 15 * 8 + 2, frame=2)
        if unit.is_invisible:
            recolor = {value: INVISIBLE_COLOR for value in range(1, 256)}
        else:
            recolor = {BANNER_REMAP_BASE + i: color for i, color in enumerate(self.database.banner_colors[BANNER])}
        canvas.draw(x, y, sprite, glass=True, recolor=recolor)

    def _draw_unit_heading(self, canvas, unit):
        if unit.transport > 0:
            canvas.draw(LEFT + 6, 18, self.archives.sprite("UNITVIEW", 34))
        else:
            canvas.draw(LEFT + 5, 5, self.archives.sprite("CITYSCAP", 103))
        figures = 1 if unit.index == HYDRA else unit.figures
        for dx, dy in FIGURE_POSITIONS[figures]:
            self._draw_figure(canvas, LEFT + 11 + dx, dy - 3, unit)
        self._title(canvas, NAME_X, 7, unit.name)

    def _draw_hero_heading(self, canvas, unit):
        canvas.draw(LEFT + 8, 4, self.archives.sprite("PORTRAIT", unit.portrait))
        canvas.draw(LEFT + 7, 3, self.archives.sprite("UNITVIEW", 33))
        self._title(canvas, NAME_X, 2, unit.hero_name)
        self._title(canvas, NAME_X, 11, "The " + unit.name)

    def _draw_costs(self, canvas, unit):
        self._small(canvas, NAME_X, 20, "Moves")
        icon = self._stat_icon(self._moves_icon(unit.move_flags))
        for i in range(unit.moves2 // 2):
            canvas.draw(LEFT + 84 + i * 8, 18, icon)
        self._small(canvas, NAME_X, 27, "Upkeep")
        self._draw_upkeep(canvas, LEFT + 85, 26, unit)
        self._small(canvas, NAME_X, 34, "Cost")
        self._small(canvas, LEFT + 73, 34, str(unit.cost))

    def _draw_upkeep(self, canvas, x, y, unit):
        amounts = ((unit.gold_upkeep, GOLD), (unit.mana_upkeep, MANA), (unit.food_upkeep, FOOD))
        for amount, resource in amounts:
            tens, ones = divmod(amount, 10)
            for _ in range(tens):
                canvas.draw(x, y, self.archives.sprite("BACKGRND", 88 + resource))
                x += 14
            for _ in range(ones):
                canvas.draw(x, y, self.archives.sprite("BACKGRND", 40 + resource))
                x += 8

    def _draw_stats(self, canvas, unit):
        ranged = unit.ranged if unit.ranged_group in (1, 2, 3) else 0
        rows = (
            (47, "Melee", ICON_MELEE, unit.melee),
            (58, "Range", self._ranged_icon(unit), ranged),
            (68, "Armor", ICON_ARMOR, unit.defense),
            (79, "Resist", ICON_RESIST, unit.resist),
            (90, "Hits", ICON_HITS, unit.hits),
        )
        for y, label, icon, value in rows:
            self._title(canvas, LEFT + 8, y, label)
            self._draw_icons(canvas, ICON_X, y, self._stat_icon(icon), value)

    def _draw_icons(self, canvas, x, y, icon, value):
        """UV_Draw_Stat_Icons(): ten to a row, the second row laid over the first."""
        for i in range(min(value, ROW_LENGTH * 2)):
            row, column = divmod(i, ROW_LENGTH)
            canvas.draw(x + column * 10 + column // 5 * 2 + row * 3, y + row * 2, icon)
        if value > ROW_LENGTH * 2:
            text = str(value)
            self._small(canvas, PANEL_WIDTH - 5 - self.small_font.text_width(text), y + 2, text)

    def _draw_specials(self, canvas, unit):
        for i, special in enumerate(unit.specials):
            x, y = LEFT + 8, SPECIALS_Y + i * SPECIAL_HEIGHT
            canvas.draw(x - 1, y - 1, self.archives.sprite("UNITVIEW", 5 + i % 8))
            canvas.draw(x, y, self._special_icon(special.icon))
            canvas.print(x + 19, y + 5, special.name, self.special_font, SPECIAL_COLORS, OUTLINE_COLOR)

    def _stat_icon(self, index):
        return self.archives.sprite("UNITVIEW", 13 + index)

    def _special_icon(self, icon):
        if isinstance(icon, tuple):
            return self.archives.sprite(*icon)
        if icon < 111:
            return self.archives.sprite("SPECIAL", icon)
        return self.archives.sprite("SPECIAL2", icon - 111)

    @staticmethod
    def _moves_icon(move_flags):
        # Moves_Type_Icon(): the first match wins
        for flag, icon in ((0x01, ICON_WALK), (0x02, ICON_SWIM), (0x08, ICON_FLY), (0x04, ICON_SWIM)):
            if move_flags & flag:
                return icon
        return ICON_WALK

    @staticmethod
    def _ranged_icon(unit):
        if unit.ranged_group == 3:
            return ICON_MAGIC
        return ICON_BOW if unit.ranged_type == RANGED_BOW else ICON_ROCK
