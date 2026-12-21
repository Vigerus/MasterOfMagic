"""test_mompedia.py — loads the real game data and draws every panel; no window needed."""
import os

from ..lbx_art import Archives
from ..unit_data import UnitDatabase
from ..unit_panel import PANEL_WIDTH, UnitPanel

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "..")


def main():
    archives = Archives(os.path.join(ROOT, "assets"))
    database = UnitDatabase(ROOT, archives)
    units = database.units
    assert len(units) == 198

    spearmen = units[46]
    assert (spearmen.name, database.group_name(spearmen)) == ("Spearmen", "Beastmen")
    assert (spearmen.melee, spearmen.defense, spearmen.resist, spearmen.hits, spearmen.cost) == (2, 2, 5, 2, 20)
    assert (units[30].hero_name, units[30].name) == ("Alorra", "Elven Archer")
    assert (units[31].hero_name, units[31].name) == ("Sir Harold", "Knight")
    assert [special.name for special in units[107].specials] == ["First Strike"]

    # the ability names must agree with the titles in the game's own help
    for unit in units:
        for special in unit.specials:
            if special in [entry for _, entry in database._abilities + database._attribs_1 + database._attribs_2]:
                assert special.name.lower() == database.help(special.help_index)[0].lower(), special.name

    panel = UnitPanel(archives, database)
    for unit in units:
        canvas = panel.draw(unit)
        assert canvas.width == PANEL_WIDTH and canvas.height <= panel.max_height()
        panel.draw_figure(unit)
    print(f"ok: {len(units)} units")


if __name__ == "__main__":
    main()
