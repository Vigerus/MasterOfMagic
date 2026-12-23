// The special abilities of a wizard, in the order of s_WIZARD.alchemy .. artificer

#ifndef DEFS_RETORTS_H
#define DEFS_RETORTS_H

#include <cstdint>

// Two bytes, as s_WIZARD_PRESET.special
enum class ERetort : int16_t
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

constexpr int ToIndex(ERetort retort)
{
    return static_cast<int>(retort);
}

#endif // DEFS_RETORTS_H
