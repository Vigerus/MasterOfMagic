"""
wizards.py — the computer players' setup that runs before the map is made (MoM/src/INITGAME.c).

It decides which of them start on Myrror, and its rolls set the random numbers the map starts from.
Only difficulty Normal is covered.
"""
NATURE, SORCERY, CHAOS, LIFE, DEATH = range(5)

ALCHEMY, WARLORD, CHAOS_MASTERY, NATURE_MASTERY, SORCERY_MASTERY, INFERNAL_POWER, DIVINE_POWER = range(7)
CHANNELER, MYRRAN = 8, 9
FAMOUS = 13
ABILITY_COUNT = 18
TWO_PICK_ABILITIES = (WARLORD, INFERNAL_POWER, DIVINE_POWER, FAMOUS, CHANNELER)

BANNER_BLUE, BANNER_GREEN, BANNER_PURPLE, BANNER_RED, BANNER_YELLOW = range(5)
BANNER_NAMES = ("Blue", "Green", "Purple", "Red", "Yellow")

PICKS = 11      # god_Normal

# spells a wizard can get, by number of books (Init_Computer_Players_Spell_Library)
COMMON_LIMIT = (0, 3, 5, 6, 7, 8, 9, 10, 10, 10, 10)
UNCOMMON_LIMIT = (0, 1, 2, 3, 4, 5, 6, 8)
RARE_LIMIT = (0, 0, 1, 2, 3, 4, 5, 6, 7, 9)
VERY_RARE_LIMIT = (0, 0, 0, 1, 2, 3, 4, 5, 6, 7)


class Wizard:
    def __init__(self, wizard_id=0, name="", banner=0, books=(0, 0, 0, 0, 0)):
        self.wizard_id = wizard_id
        self.name = name
        self.banner = banner
        self.books = list(books)
        self.abilities = [False] * ABILITY_COUNT

    @property
    def myrran(self):
        return self.abilities[MYRRAN]

    def picks_used(self):
        used = sum(self.books)
        for ability, owned in enumerate(self.abilities):
            if owned:
                used += 3 if ability == MYRRAN else 2 if ability in TWO_PICK_ABILITIES else 1
        return used


def human_wizard():
    """The player of assets/test_worldgen.ini, so a seed gives the same world as DeMoM --newgame with that file."""
    return Wizard(6, "You", BANNER_YELLOW, (2, 4, 2, 2, 0))


def create_wizards(rng, data, player_count):
    """Init_Computer_Players()"""
    wizards = [human_wizard()]
    for _ in range(1, player_count):
        taken = [wizard.wizard_id for wizard in wizards]
        wizard_id = rng.random(14) - 1
        while wizard_id in taken:
            wizard_id = rng.random(14) - 1
        wizards.append(Wizard(wizard_id))

    for wizard in wizards[1:]:
        wizard.name, life, sorcery, nature, death, chaos, special = data.wizard_presets[wizard.wizard_id]
        wizard.books = [nature, sorcery, chaos, life, death]
        rng.random(5)       # only used above difficulty Normal
        if special >= 0:
            wizard.abilities[special] = True

    for wizard in wizards[1:]:
        for itr in range(rng.random(3)):
            trait = rng.random(6)
            if trait == 6:
                wizard.abilities[itr] = False       # OGBUG: clears one ability by the wrong index, not all of them
            else:
                realm = (LIFE, DEATH, CHAOS, NATURE, SORCERY)[trait - 1]
                if wizard.books[realm] > 1:
                    wizard.books[realm] -= 1

    for wizard in wizards[1:]:
        while wizard.picks_used() < PICKS:
            _add_trait(rng, wizard)

    _choose_banners(rng, wizards)
    for wizard in wizards:
        _roll_spell_library(rng, data, wizard)
    return wizards


def _add_trait(rng, wizard):
    books = wizard.books
    picks_used = wizard.picks_used()
    trait = rng.random(8)
    value = min(1 + rng.random(4), PICKS - picks_used, 12 - sum(books))
    if value <= 0:
        trait = 6
    if trait < 6:
        realm = (LIFE, DEATH, NATURE, SORCERY, CHAOS)[trait - 1]
        opposite = {LIFE: DEATH, DEATH: LIFE}.get(realm)
        if books[realm] < 11 and (opposite is None or books[opposite] == 0):
            books[realm] = min(books[realm] + value, 11)
        return

    abilities = wizard.abilities
    ability = rng.random(ABILITY_COUNT) - 1
    if CHAOS_MASTERY <= ability <= DIVINE_POWER:
        shelf = list(books)
        for mastery, realm in ((CHAOS_MASTERY, CHAOS), (NATURE_MASTERY, NATURE), (SORCERY_MASTERY, SORCERY)):
            if abilities[mastery]:
                shelf[realm] = 0
        for power, realm in ((DIVINE_POWER, LIFE), (INFERNAL_POWER, DEATH)):
            if abilities[power] or PICKS - 2 < picks_used:
                shelf[realm] = 0
        if sum(shelf):
            realm = rng.weighted_choice(shelf)
            abilities[(NATURE_MASTERY, SORCERY_MASTERY, CHAOS_MASTERY, DIVINE_POWER, INFERNAL_POWER)[realm]] = True
    elif ability in (WARLORD, CHANNELER, FAMOUS):
        if PICKS - 1 > picks_used:
            abilities[ability] = True
    elif ability == MYRRAN:
        if PICKS - 2 > picks_used:
            abilities[ability] = True
    else:
        abilities[ability] = True


def _choose_banners(rng, wizards):
    taken = {wizards[0].banner}
    for wizard in wizards[1:]:
        for realm, banner in ((NATURE, BANNER_GREEN), (CHAOS, BANNER_RED), (SORCERY, BANNER_BLUE), (DEATH, BANNER_PURPLE)):
            if wizard.books[realm] > 3 and banner not in taken:
                break
        else:
            banner = rng.random(5) - 1
            while banner in taken:
                banner = rng.random(5) - 1
        wizard.banner = banner
        taken.add(banner)


def _roll_spell_library(rng, data, wizard):
    """The spells themselves do not matter here, only how many rolls picking them takes."""
    for realm, books in enumerate(wizard.books):
        if books in (0, 11):
            continue
        start_spells = [(spell - 1) % 40 for spell in data.default_spells[realm][:books - 1]]
        _roll_spells(rng, {spell for spell in start_spells if spell < 10}, COMMON_LIMIT[books])
        if books <= 7:
            _roll_spells(rng, set(), UNCOMMON_LIMIT[books])
        if books <= 9:
            _roll_spells(rng, set(), RARE_LIMIT[books])
            _roll_spells(rng, set(), VERY_RARE_LIMIT[books])


def _roll_spells(rng, chosen, limit):
    while len(chosen) < limit:
        chosen.add(rng.random(10) - 1)
