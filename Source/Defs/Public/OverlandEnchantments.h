// The enchantments a wizard casts on the whole world, in the order of s_WIZARD.Globals

#ifndef DEFS_OVERLAND_ENCHANTMENTS_H
#define DEFS_OVERLAND_ENCHANTMENTS_H

#include <cstdint>

// Two bytes, as s_SPELL_DATA.oe_idx
enum class EOverlandEnchantment : int16_t
{
    EternalNight = 0,
    EvilOmens,
    ZombieMastery,
    AuraOfMajesty,
    WindMastery,
    SuppressMagic,
    TimeStop,
    NaturesAwareness,
    NaturesWrath,
    HerbMastery,
    ChaosSurge,
    DoomMastery,
    GreatWasting,
    MeteorStorms,
    Armageddon,
    Tranquility,
    LifeForce,
    Crusade,
    JustCause,
    HolyArms,
    PlanarSeal,
    CharmOfLife,
    DetectMagic,
    Awareness,

    Count
};

constexpr int ToIndex(EOverlandEnchantment enchantment)
{
    return static_cast<int>(enchantment);
}

#endif // DEFS_OVERLAND_ENCHANTMENTS_H
