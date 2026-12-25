#include "HeroUtils.h"

#include <algorithm>
#include <cstddef>

#include "IWizards.h"
#include "RandomGenerator.h"
#include "SpellDefs.h"

namespace
{

constexpr int FameForAll = 200;
constexpr int AttemptsForPrisoner = 100;
constexpr int AttemptsForHire = 10;

struct FNeededBook
{
    EUnitType Hero;
    int Realm;
};

constexpr std::array NeededBooks =
{
    FNeededBook{EUnitType::HeroPriestess, sbr_Life},
    FNeededBook{EUnitType::HeroPaladin, sbr_Life},
    FNeededBook{EUnitType::HeroBlackKnight, sbr_Death},
    FNeededBook{EUnitType::HeroNecromancer, sbr_Death}
};


EUnitType RollType(EHeroClass Class, IRandom & Random)
{
    // The champions are the types from Unknown to Chaos Warrior. The Chosen is never picked.
    constexpr int FirstChampion = ToIndex(EUnitType::HeroUnknown);
    constexpr int Chosen = ToIndex(EUnitType::HeroChosen);
    switch(Class)
    {
        case EHeroClass::Hero:
            return static_cast<EUnitType>(Random.Roll(FirstChampion) - 1);
        case EHeroClass::Champion:
            return static_cast<EUnitType>(FirstChampion + Random.Roll(Chosen - FirstChampion) - 1);
        default:
            return static_cast<EUnitType>(Random.Roll(Chosen) - 1);
    }
}

} // namespace


std::optional<EUnitType> HeroUtils::PickRandom(std::span<const FHero> Candidates, EHeroClass Class, const FWizard & Wizard, std::optional<int> Fame,
    const FUnitTypeTable & UnitTypes, IRandom & Random)
{
    const auto WouldJoin = [&](EUnitType Type)
    {
        const bool bIsCandidate = std::any_of(Candidates.begin(), Candidates.end(), [Type](const FHero & Hero) { return Hero.Type == Type; });
        const bool bHasBooks = std::all_of(NeededBooks.begin(), NeededBooks.end(),
            [&Wizard, Type](const FNeededBook & Needed) { return (Needed.Hero != Type) || (Wizard.Books[static_cast<size_t>(Needed.Realm)] > 0); });
        const int NeededFame = (UnitTypes[static_cast<size_t>(ToIndex(Type))].Cost - 100) / 10;
        return bIsCandidate && bHasBooks && (NeededFame <= Fame.value_or(FameForAll));
    };

    const int AttemptCount = Fame ? AttemptsForHire : AttemptsForPrisoner;
    for(int Attempt = 0; Attempt < AttemptCount; Attempt++)
    {
        const EUnitType Type = RollType(Class, Random);
        if(WouldJoin(Type))
        {
            return Type;
        }
    }
    if(Class == EHeroClass::Champion)
    {
        // Original bug: the attempts are not counted anew for any other hero, so there is only one.
        const EUnitType Type = RollType(EHeroClass::Any, Random);
        if(WouldJoin(Type))
        {
            return Type;
        }
    }
    return std::nullopt;
}


std::array<int, NUM_HERO_ITEM_SLOTS> HeroUtils::GetItemSlots(int HeroType)
{
    switch(HeroType)
    {
        case ht_Archer:
            return {ist_Bow_Slot, ist_Armor_Slot, ist_Misc_Slot};
        case ht_Battlecaster:
            return {ist_SwordStaff_Slot, ist_Armor_Slot, ist_Misc_Slot};
        case ht_Mage:
            return {ist_Staff_Slot, ist_Misc_Slot, ist_Misc_Slot};
        default:
            return {ist_Sword_Slot, ist_Armor_Slot, ist_Misc_Slot};
    }
}
