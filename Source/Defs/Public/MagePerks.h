// The special abilities of a wizard, in the order of s_WIZARD.alchemy .. artificer

#ifndef DEFS_MAGE_PERKS_H
#define DEFS_MAGE_PERKS_H

#include <cstdint>

// Two bytes, as s_WIZARD_PRESET.special
enum class EMagePerk : int16_t
{
    None = -1,

    Alchemy = 0,
    Warlord,
    ChaosMastery,
    NatureMastery,
    SorceryMastery,
    InfernalPower,
    DivinePower,
    SageMaster,
    Channeler,
    Myrran,
    Archmage,
    ManaFocusing,
    NodeMastery,
    Famous,
    Runemaster,
    Conjurer,
    Charismatic,
    Artificer,

    Count
};

constexpr int ToIndex(EMagePerk perk)
{
    return static_cast<int>(perk);
}

#endif // DEFS_MAGE_PERKS_H
