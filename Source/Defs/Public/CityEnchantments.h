// The enchantments on a town, in the order of s_CITY.enchantments

#ifndef DEFS_CITY_ENCHANTMENTS_H
#define DEFS_CITY_ENCHANTMENTS_H

#include <cstdint>

// Two bytes, as s_SPELL_DATA.ce_idx
enum class ECityEnchantment : int16_t
{
    WallOfFire = 0,
    ChaosRift,
    DarkRituals,
    EvilPresence,
    CursedLands,
    Pestilence,
    CloudOfShadow,
    Famine,
    FlyingFortress,
    NatureWard,
    SorceryWard,
    ChaosWard,
    LifeWard,
    DeathWard,
    NaturesEye,
    EarthGate,
    StreamOfLife,
    GaiasBlessing,
    Inspirations,
    Prosperity,
    AstralGate,
    HeavenlyLight,
    Consecration,
    WallOfDarkness,
    AltarOfBattle,
    Nightshade,

    Count
};

constexpr int ToIndex(ECityEnchantment enchantment)
{
    return static_cast<int>(enchantment);
}

#endif // DEFS_CITY_ENCHANTMENTS_H
