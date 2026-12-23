"""game_data.py — the tables and constants the world generator needs, read from the C source and the LBX files."""
import re
import struct
from types import SimpleNamespace

from tools.mompedia.lbx_art import Archives
from tools.mompedia.unit_data import UnitDatabase

CITY_NAME_LENGTH = 14


class GameData:
    def __init__(self, root_dir, assets_dir):
        self.archives = Archives(assets_dir)
        database = UnitDatabase(root_dir, self.archives)
        self.units = database.units
        self.race_names = database.race_names

        source = database._source
        for header in ("MoM/src/TerrType.h", "MoM/src/RACETYPE.h", "MoM/src/NewGame.h", "MoM/src/Spellbook.h"):
            source.read(header)
        self.constants = SimpleNamespace(**source.constants)

        text = source.read("MoM/src/NewGame.c")
        # name, life, sorcery, nature, death, chaos, special
        self.wizard_presets = [(row[0].strip('"'), *map(source.value, row[1:]))
                               for row in source.rows(text, "_wizard_presets_table")]
        self.default_spells = [[source.value(cell) for cell in row] for row in source.rows(text, "_default_spells")]

        text = source.read("MoM/src/MainScr_Maps.c")
        colors = [int(value, 0) for value in source.initializer(text, "COL_City_Banner").split(",") if value.strip()]
        self.city_banner_colors = [colors[i:i + 5] for i in range(0, len(colors), 5)]

        text = source.read("MoM/src/MAPGEN.c")
        rows = re.search(r"\bTILE_River_Types\[16\]\[4\]\s*=\s*\{(.*?)\}\s*;", text, re.S).group(1)
        self.river_types = [[source.value(cell) for cell in row.split(",")] for row in re.findall(r"\{([^{}]*)\}", rows + "}")]

        self.terrtype = struct.unpack("<1280h", b"".join(self.archives.records("TERRTYPE", 0)))
        self.city_names = [[_c_string(record[i:i + CITY_NAME_LENGTH]) for i in range(0, len(record), CITY_NAME_LENGTH)]
                           for record in self.archives.records("CITYNAME", 0)]


def _c_string(data):
    return data.split(b"\0")[0].decode("latin-1")
