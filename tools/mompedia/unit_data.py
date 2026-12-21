"""
unit_data.py — unit and hero data, read from the game's C source when Mompedia starts.

There is no second copy of the numbers to keep in sync: edit _unit_type_table[] and Mompedia shows the edit.
"""
import os
import re

NUM_HEROES = 35
FIRST_RACE_UNIT = 39
FIRST_FANTASTIC = 154
RACE_STANDARD = 14

UNIT_FIELDS = (
    "melee", "ranged", "ranged_type", "ammo", "to_hit", "defense", "resist", "moves2", "cost", "upkeep", "race",
    "portrait", "hero_type", "pict", "hits", "sight", "transport", "figures", "construction", "special_attack",
    "move_flags", "attribs_1", "attribs_2", "abilities", "attack_flags", "sound",
)

# _unit_type_table[] has the names of these two heroes swapped.
HERO_TITLE_FIXES = {30: "Elven Archer", 31: "Knight"}

# unit_attack_flag_names[] has no "First Strike", so the names after it are off by one; keyed by flag here.
ATTACK_FLAG_NAMES = {
    0x0001: "Armor Piercing",
    0x0002: "First Strike",
    0x0004: "Poison",
    0x0008: "Life Steal",
    0x0010: "Automatic Damage",
    0x0020: "Destruction",
    0x0040: "Illusion",
    0x0080: "Stoning Touch",
    0x0200: "Death Touch",
    0x0400: "Power Drain",
    0x0800: "Dispel Evil",
}
ATTACK_POISON = 0x0004
ATTACK_STONING_TOUCH = 0x0080

MOVE_TELEPORT = 0x10
MOVE_FORESTER = 0x20
MOVE_MOUNTAINEER = 0x40
MOVE_MERGING = 0x80

ATTRIB_1_DEMON_1 = 0x0800
ATTRIB_1_DEMON_2 = 0x1000
ATTRIB_1_CASTER_20 = 0x2000
ATTRIB_1_CASTER_40 = 0x4000

ABILITY_FANTASTIC = 0x0001
ABILITY_INVISIBILITY = 0x0040

RANGED_BOW = 20
RANGED_STONE_GAZE = 103
RANGED_DOOM_GAZE = 104
RANGED_DEATH_GAZE = 105

HERO_NOBLE = 0x20000000
HERO_CHOSEN = 34

# Flag -> (name, super, value at hero level 1), from USW_Build_Effect_List() with Level == 0.
HERO_ABILITIES = {
    0x00000001: ("Leadership", False, 0),
    0x00000002: ("Leadership", True, 0),
    0x00000008: ("Legendary", False, 0),
    0x00000010: ("Legendary", True, 4),
    0x00000040: ("Blademaster", False, 0),
    0x00000080: ("Blademaster", True, 0),
    0x00000200: ("Armsmaster", False, 2),
    0x00000400: ("Armsmaster", True, 3),
    0x00001000: ("Constitution", False, 1),
    0x00002000: ("Constitution", True, 3),
    0x00008000: ("Might", False, 1),
    0x00010000: ("Might", True, 3),
    0x00040000: ("Arcane Power", False, 1),
    0x00080000: ("Arcane Power", True, 3),
    0x00200000: ("Sage", False, 3),
    0x00400000: ("Sage", True, 4),
    0x01000000: ("Prayermaster", False, 1),
    0x02000000: ("Prayermaster", True, 3),
    0x04000000: ("Agility", True, 3),
    0x08000000: ("Lucky", False, 0),
    0x10000000: ("Charmed", False, 0),
    0x20000000: ("Noble", False, 0),
    0x80000000: ("Agility", False, 1),
}
SUPER_MARK = "}"            # drawn as a star by the game font

RANDOM_PICK_KINDS = {0: "warrior", 1: "mage", 2: "warrior or mage"}


class Special:
    def __init__(self, name, icon, help_index):
        self.name = name
        self.icon = icon
        self.help_index = help_index


class Unit:
    def __init__(self, index, name, fields):
        self.index = index
        self.name = name
        self.hero_name = None
        self.hero_flags = 0
        self.casting_skill = 0
        self.random_picks = 0
        self.random_pick_kind = 0
        self.specials = []
        for key, value in zip(UNIT_FIELDS, fields):
            setattr(self, key, value)

    @property
    def is_hero(self):
        return self.index < NUM_HEROES

    @property
    def is_fantastic(self):
        return bool(self.abilities & ABILITY_FANTASTIC)

    @property
    def is_invisible(self):
        return bool(self.abilities & ABILITY_INVISIBILITY)

    @property
    def ranged_group(self):
        """1 boulder, 2 missile, 3 magic, 10 thrown / breath / gaze, 0 none."""
        return max(self.ranged_type, 0) // 10

    @property
    def gold_upkeep(self):
        if self.is_fantastic or self.index == HERO_CHOSEN or self.hero_flags & HERO_NOBLE:
            return 0
        return self.upkeep

    @property
    def mana_upkeep(self):
        return self.upkeep if self.is_fantastic else 0

    @property
    def food_upkeep(self):
        return 0 if self.is_fantastic or self.is_hero else 1


class CSource:
    """Just enough C to read the game's data tables: comments, #define and enum constants, initializers."""

    def __init__(self, root):
        self.root = root
        self.constants = {}
        self.strings = {}

    def read(self, path):
        with open(os.path.join(self.root, *path.split("/")), encoding="latin-1") as f:
            text = re.sub(r"/\*.*?\*/|//[^\n]*", " ", f.read(), flags=re.S)
        for name, value in re.findall(r"^[ \t]*#define[ \t]+(\w+)[ \t]+(0[xX][0-9A-Fa-f]+|-?\d+)[ \t]*$", text, re.M):
            self.constants.setdefault(name, int(value, 0))
        for body in re.findall(r"\benum\s+\w*\s*\{(.*?)\}", text, re.S):
            for name, value in re.findall(r"(\w+)\s*=\s*(0[xX][0-9A-Fa-f]+|-?\d+)", body):
                self.constants.setdefault(name, int(value, 0))
        self.strings.update(re.findall(r'\bchar\s+(\w+)\[\w*\]\s*=\s*"([^"]*)"', text))
        return text

    @staticmethod
    def initializer(text, table):
        found = re.search(r"\b" + table + r"\s*\[\w*\]\s*=\s*\{(.*?)\}\s*;", text, re.S)
        if found is None:
            raise ValueError(f"table {table}[] not found in the game source")
        return found.group(1)

    def rows(self, text, table):
        return [[cell.strip() for cell in row.split(",") if cell.strip()]
                for row in re.findall(r"\{([^{}]*)\}", self.initializer(text, table) + "}")]

    def names(self, text, table):
        return [self.strings[name] for name in re.findall(r"\w+", self.initializer(text, table))]

    def value(self, expression):
        result = 0
        for term in expression.strip("() ").split("|"):
            term = term.strip()
            result |= self.constants[term] if term in self.constants else int(term, 0)
        return result


def _subscript(cell):
    return int(re.search(r"\[\s*(\d+)\s*\]", cell).group(1))


class UnitDatabase:
    def __init__(self, root, archives):
        source = CSource(root)
        for header in ("MoX/src/MOM_DEF.h", "MoX/src/Help.h", "MoM/src/UNITTYPE.h", "MoM/src/UnitView.h", "MoM/src/Spellbook.h"):
            source.read(header)
        self._source = source

        text = source.read("MoM/src/UNITTYPE.c")
        names = source.names(text, "_unit_type_names")
        self.units = []
        for index, row in enumerate(source.rows(text, "_unit_type_table")):
            if len(row) != len(UNIT_FIELDS) + 1:
                raise ValueError(f"_unit_type_table[{index}] has {len(row)} fields, expected {len(UNIT_FIELDS) + 1}")
            name = HERO_TITLE_FIXES.get(index, names[_subscript(row[0])])
            self.units.append(Unit(index, name, [source.value(cell) for cell in row[1:]]))

        text = source.read("MoM/src/RACETYPE.c")
        self.race_names = source.names(text, "_race_type_names")

        text = source.read("MoX/src/MOM_DAT.c")
        colors = [int(value, 0) for value in source.initializer(text, "COL_Banners").split(",") if value.strip()]
        self.banner_colors = [colors[i:i + 5] for i in range(0, len(colors), 5)]

        self._load_heroes(source.read("MoM/src/NewGame.c"), archives)
        self._load_specials(source.read("MoM/src/UnitView.c"))
        self._help = archives.records("HELP", 2)

    def _load_heroes(self, text, archives):
        name_records = archives.records("NAMES", 0)     # one set of names per player; the human's comes first
        templates = self._source.rows(text, "_hero_premade_table")
        for unit, row in zip(self.units[:NUM_HEROES], templates):
            unit.random_picks, unit.random_pick_kind, unit.hero_flags, unit.casting_skill = map(self._source.value, row[:4])
            unit.hero_name = _c_string(name_records[unit.index])

    def _load_specials(self, text):
        value = self._source.value

        def table(name, names_table):
            names = self._source.names(text, names_table)
            for row in self._source.rows(text, name):
                index = _subscript(row[0])
                yield value(row[1]), Special(names[index] if index < len(names) else "", value(row[2]), value(row[3]))

        self._hero_icons = {value(row[0]): (value(row[1]), value(row[2]))
                            for row in self._source.rows(text, "USW_HeroAbilities")}
        self._abilities = list(table("USW_Abilities", "unit_ability_names"))
        self._attribs_1 = list(table("USW_Attributes_1", "unit_attribute_1_names"))
        self._attribs_2 = list(table("USW_Attributes_2", "unit_attribute_2_names"))
        self._attack_flags = list(table("USW_ATK_Flags", "unit_attack_flag_names"))
        self._special_ranged = dict(table("USW_SR_Attacks", "unit_sr_attack_names"))
        for unit in self.units:
            unit.specials = self._specials_of(unit)

    def _special(self, name, icon, help_name):
        return Special(name, self._source.constants[icon] if isinstance(icon, str) else icon, self._source.constants[help_name])

    def _specials_of(self, unit):
        """
        Prod_Build_Specials_List(), plus what only the full unit window lists (USW_Build_Effect_List()):
        hero abilities, casters, ammo, To Hit, merging and demon summoning.
        """
        specials = []

        for flag, (icon, help_index) in self._hero_icons.items():
            if unit.is_hero and unit.hero_flags & flag:
                specials.append(Special(self._hero_ability_name(flag), icon, help_index))

        mana = 0
        if unit.casting_skill > 0:
            mana = (unit.casting_skill + 1) * 5 // 2
        elif unit.attribs_1 & ATTRIB_1_CASTER_20:
            mana = 20
        elif unit.attribs_1 & ATTRIB_1_CASTER_40:
            mana = 40
        if mana:
            specials.append(self._special(f"Caster {mana} mp", "SPECIAL_ICON_CASTER", "HLP_CASTER"))

        if unit.ranged_group in (1, 2, 3) and unit.ammo > 0 and not mana:
            shot = {1: "Rock", 2: "Arrow" if unit.ranged_type == RANGED_BOW else "Bullet", 3: "Spell"}[unit.ranged_group]
            plural = "s" if unit.ammo > 1 else ""
            specials.append(self._special(f"{shot}{plural} x{unit.ammo}", "SPECIAL_ICON_QUIVER", "HLP_QUIVER"))

        if unit.to_hit:
            specials.append(self._special(f"+{unit.to_hit} To Hit", 125, "HLP_TOHIT_PLUS"))
        if unit.construction > 0:
            specials.append(self._special("Construction", "SPECIAL_ICON_CONSTRUCTION", "HLP_CONSTRUCTION"))
        if unit.sight > 1:
            rank = ("", "I", "II", "III", "IV")[unit.sight]
            specials.append(self._special(f"Scouting {rank}", "SPECIAL_ICON_SCOUTING", "HLP_SCOUTING"))
        if unit.move_flags & MOVE_MERGING:
            specials.append(self._special("Merging", ("ITEMISC", 18), "HLP_MERGING"))
        if unit.move_flags & MOVE_TELEPORT:
            specials.append(self._special("Teleporting", "SPECIAL_ICON_TELEPORTING", "HLP_TELEPORTING"))
        if unit.move_flags & MOVE_FORESTER and unit.move_flags & MOVE_MOUNTAINEER:
            specials.append(self._special("Pathfinding", "SPECIAL_ICON_PATHFINDING", "HLP_PATHFINDING_Ab"))
        elif unit.move_flags & MOVE_FORESTER:
            specials.append(self._special("Forester", "SPECIAL_ICON_FORESTER", "HLP_FORESTER_Ab"))
        elif unit.move_flags & MOVE_MOUNTAINEER:
            specials.append(self._special("Mountaineer", "SPECIAL_ICON_MOUNTAINEER", "HLP_MOUNTAINEER_Ab"))

        specials += [special for flag, special in self._abilities if unit.abilities & flag]

        demons = bool(unit.attribs_1 & ATTRIB_1_DEMON_1) + 2 * bool(unit.attribs_1 & ATTRIB_1_DEMON_2)
        if demons:
            specials.append(self._special(f"Summon Demons {demons}", "SPECIAL_ICON_SUMMON_DEMONS", "HLP_SUMMON_DEMONS"))

        specials += [special for flag, special in self._attribs_1 if unit.attribs_1 & flag]
        specials += [special for flag, special in self._attribs_2 if unit.attribs_2 & flag]

        for flag, special in self._attack_flags:
            if unit.attack_flags & flag:
                name = ATTACK_FLAG_NAMES[flag]
                if flag in (ATTACK_POISON, ATTACK_STONING_TOUCH):
                    name += f" {unit.special_attack}"
                specials.append(Special(name, special.icon, special.help_index))

        ranged_types = [unit.ranged_type] if unit.ranged_type in self._special_ranged else []
        if unit.ranged_type == RANGED_DOOM_GAZE:
            ranged_types += [RANGED_DEATH_GAZE, RANGED_STONE_GAZE]
        for ranged_type in ranged_types:
            special = self._special_ranged[ranged_type]
            strength = unit.special_attack if ranged_type in (RANGED_STONE_GAZE, RANGED_DEATH_GAZE) else unit.ranged
            specials.append(Special(f"{special.name} {strength}", special.icon, special.help_index))

        return specials

    @staticmethod
    def _hero_ability_name(flag):
        name, is_super, bonus = HERO_ABILITIES[flag]
        if is_super:
            name += SUPER_MARK
        if name.startswith("Sage"):
            return f"{name} {bonus} rp"
        return f"{name} +{bonus}" if bonus else name

    def group_name(self, unit):
        if unit.is_hero:
            return "Heroes"
        if unit.race == RACE_STANDARD:
            return "Common"
        return self.race_names[unit.race]

    def help(self, index):
        """(title, text) of a HELP.LBX entry, as the game shows on a right-click."""
        record = self._help[index]
        return _c_string(record[:30]).title(), _c_string(record[48:]).replace("\x14", "\n").replace("\r", "\n")


def _c_string(data):
    return data.split(b"\0")[0].decode("latin-1")
