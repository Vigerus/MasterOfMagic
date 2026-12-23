// Every unit type in the game, the same order as _unit_type_table

#ifndef DEFS_UNIT_TYPES_H
#define DEFS_UNIT_TYPES_H

#include <cstdint>

// One byte, as s_UNIT.type
enum class EUnitType : uint8_t
{
    // Heroes
    HeroDwarf = 0,
    HeroBarbarian,
    HeroSage,
    HeroDervish,
    HeroBeastmaster,
    HeroBard,
    HeroOrcWarrior,
    HeroHealer,
    HeroHuntress,
    HeroThief,
    HeroDruid,
    HeroWarMonk,
    HeroWarriorMage,
    HeroMagician,
    HeroAssassin,
    HeroWindMage,
    HeroRanger,
    HeroDraconian,
    HeroWitch,
    HeroGoldenOne,
    HeroNinja,
    HeroRogue,
    HeroAmazon,
    HeroWarlock,
    HeroUnknown,
    HeroIllusionist,
    HeroSwordsman,
    HeroPriestess,
    HeroPaladin,
    HeroBlackKnight,
    HeroElvenArcher,
    HeroKnight,
    HeroNecromancer,
    HeroChaosWarrior,
    HeroChosen,

    // Any race
    Trireme = 35,
    Galley,
    Catapult,
    Warship,

    // Barbarian
    BarbarianSpearmen = 39,
    BarbarianSwordsmen,
    BarbarianBowmen,
    BarbarianCavalry,
    BarbarianShaman,
    BarbarianSettlers,
    Berserkers,

    // Beastman
    BeastmanSpearmen = 46,
    BeastmanSwordsmen,
    BeastmanHalberdiers,
    BeastmanBowmen,
    BeastmanPriests,
    BeastmanMagicians,
    BeastmanEngineers,
    BeastmanSettlers,
    Centaurs,
    Manticores,
    Minotaurs,

    // Dark Elf
    DarkElfSpearmen = 57,
    DarkElfSwordsmen,
    DarkElfHalberdiers,
    DarkElfCavalry,
    DarkElfPriests,
    DarkElfSettlers,
    Nightblades,
    Warlocks,
    Nightmares,

    // Draconian
    DraconianSpearmen = 66,
    DraconianSwordsmen,
    DraconianHalberdiers,
    DraconianBowmen,
    DraconianShaman,
    DraconianMagicians,
    DraconianEngineers,
    DraconianSettlers,
    DoomDrakes,
    AirShip,

    // Dwarf
    DwarfSwordsmen = 76,
    DwarfHalberdiers,
    DwarfEngineers,
    Hammerhands,
    SteamCannon,
    Golem,
    DwarfSettlers,

    // Gnoll
    GnollSpearmen = 83,
    GnollSwordsmen,
    GnollHalberdiers,
    GnollBowmen,
    GnollSettlers,
    WolfRiders,

    // Halfling
    HalflingSpearmen = 89,
    HalflingSwordsmen,
    HalflingBowmen,
    HalflingShaman,
    HalflingSettlers,
    Slingers,

    // High Elf
    HighElfSpearmen = 95,
    HighElfSwordsmen,
    HighElfHalberdiers,
    HighElfCavalry,
    HighElfMagicians,
    HighElfSettlers,
    Longbowmen,
    ElvenLords,
    Pegasai,

    // High Man
    HighManSpearmen = 104,
    HighManSwordsmen,
    HighManBowmen,
    HighManCavalry,
    HighManPriests,
    HighManMagicians,
    HighManEngineers,
    HighManSettlers,
    HighManPikemen,
    Paladins,

    // Klackon
    KlackonSpearmen = 114,
    KlackonSwordsmen,
    KlackonHalberdiers,
    KlackonEngineers,
    KlackonSettlers,
    StagBeetle,

    // Lizardman
    LizardmanSpearmen = 120,
    LizardmanSwordsmen,
    LizardmanHalberdiers,
    Javelineers,
    LizardmanShaman,
    LizardmanSettlers,
    DragonTurtle,

    // Nomad
    NomadSpearmen = 127,
    NomadSwordsmen,
    NomadBowmen,
    NomadPriests,
    NomadMagicians,
    NomadSettlers,
    Horsebowmen,
    NomadPikemen,
    Rangers,
    Griffins,

    // Orc
    OrcSpearmen = 137,
    OrcSwordsmen,
    OrcHalberdiers,
    OrcBowmen,
    OrcCavalry,
    OrcShaman,
    OrcMagicians,
    OrcEngineers,
    OrcSettlers,
    WyvernRiders,

    // Troll
    TrollSpearmen = 147,
    TrollSwordsmen,
    TrollHalberdiers,
    TrollShaman,
    TrollSettlers,
    WarTrolls,
    WarMammoths,

    // Arcane
    MagicSpirit = 154,

    // Chaos
    HellHounds = 155,
    Gargoyles,
    FireGiant,
    FireElemental,
    ChaosSpawn,
    Chimera,
    DoomBat,
    Efreet,
    Hydra,
    GreatDrake,

    // Death
    Skeletons = 165,
    Ghouls,
    NightStalker,
    Werewolves,
    Demon,
    Wraiths,
    ShadowDemons,
    DeathKnights,
    DemonLord,
    Zombies,

    // Life
    Unicorns = 175,
    GuardianSpirit,
    Angel,
    ArchAngel,

    // Nature
    WarBears = 179,
    Sprites,
    Cockatrices,
    Basilisk,
    GiantSpiders,
    StoneGiant,
    Colossus,
    Gorgons,
    EarthElemental,
    Behemoth,
    GreatWyrm,

    // Sorcery
    FloatingIsland = 190,
    PhantomBeast,
    PhantomWarriors,
    StormGiant,
    AirElemental,
    Djinn,
    SkyDrake,
    Nagas,

    Count
};

// For table lookups, and for code that still keeps the unit type in an integer
constexpr int ToIndex(EUnitType type)
{
    return static_cast<int>(type);
}

#endif // DEFS_UNIT_TYPES_H
