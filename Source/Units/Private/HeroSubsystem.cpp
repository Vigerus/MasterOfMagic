#include "HeroSubsystem.h"

#include <algorithm>
#include <cassert>
#include <iterator>

#include "HeroAbilities.h"
#include "HeroDefs.h"
#include "IWizards.h"
#include "RandomGenerator.h"
#include "SpellDefs.h"

namespace
{

// So many wizards get heroes, also when fewer play. Otherwise all random numbers after it change.
constexpr size_t RolledWizardCount = 5;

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


size_t ToSlot(EUnitType Type)
{
    return static_cast<size_t>(ToIndex(Type));
}


bool IsHero(EUnitType Type)
{
    return (ToIndex(Type) >= 0) && (ToIndex(Type) < NUM_HERO_TYPES);
}

} // namespace


void FHero::Serialize(FArchive & Archive)
{
    Archive << State << Level << Abilities << CastingSkill << Spells << Name << Experience;
    Archive.Require((Level >= 0) && (Level <= HL_DEMIGOD));
}


void FHeroSubsystem::FHeroesOfWizard::Serialize(FArchive & Archive)
{
    Archive << Wizard << Heroes;
    Archive.Require(Wizard.IsValid());
}


void FHeroSubsystem::Roll()
{
    assert((HeroTypes.size() == NUM_HERO_TYPES) && (UnitTypes.size() >= NUM_HERO_TYPES));

    const std::vector<FWizardId> Players = Wizards.GetAll();
    AllHeroes.clear();
    for(size_t Index = 0; Index < std::max(Players.size(), RolledWizardCount); Index++)
    {
        FHeroesOfWizard Rolled;
        for(size_t Type = 0; Type < Rolled.Heroes.size(); Type++)
        {
            Rolled.Heroes[Type] = RollHero(Index, static_cast<EUnitType>(Type));
        }
        if(Index < Players.size())
        {
            Rolled.Wizard = Players[Index];
            AllHeroes.push_back(Rolled);
        }
    }
}


FHero FHeroSubsystem::RollHero(size_t WizardIndex, EUnitType Type)
{
    const FHeroTypeInfo & Info = HeroTypes[ToSlot(Type)];
    const FHeroTalents Talents = RollHeroTalents(Type, Info, UnitTypes[ToSlot(Type)], Random);

    FHero Hero;
    Hero.Abilities = Talents.Abilities;
    Hero.CastingSkill = Talents.CastingSkill;
    Hero.Spells = Info.Spells;
    if(WizardIndex < Info.Names.size())
    {
        Hero.Name = Info.Names[WizardIndex];
    }
    return Hero;
}


const FHeroSubsystem::FHeroesOfWizard * FHeroSubsystem::Find(FWizardId Wizard) const
{
    const auto Found = std::find_if(AllHeroes.begin(), AllHeroes.end(), [Wizard](const FHeroesOfWizard & Heroes) { return Heroes.Wizard == Wizard; });
    return (Found != AllHeroes.end()) ? &*Found : nullptr;
}


const FHero & FHeroSubsystem::Get(FWizardId Wizard, EUnitType Type) const
{
    const FHeroesOfWizard * Found = Find(Wizard);
    assert(Found && IsHero(Type));
    return (Found && IsHero(Type)) ? Found->Heroes[ToSlot(Type)] : UnknownHero;
}


void FHeroSubsystem::Set(FWizardId Wizard, EUnitType Type, const FHero & Hero)
{
    assert(Wizard.IsValid() && IsHero(Type));
    if(!Wizard.IsValid() || !IsHero(Type))
    {
        return;
    }
    auto Found = std::find_if(AllHeroes.begin(), AllHeroes.end(), [Wizard](const FHeroesOfWizard & Heroes) { return Heroes.Wizard == Wizard; });
    if(Found == AllHeroes.end())
    {
        Found = AllHeroes.insert(Found, FHeroesOfWizard{Wizard, {}});
    }
    Found->Heroes[ToSlot(Type)] = Hero;
}


std::vector<EUnitType> FHeroSubsystem::GetDead(FWizardId Wizard) const
{
    std::vector<EUnitType> Result;
    // The Chosen is the last type and never comes back.
    for(int Type = 0; Type < ToIndex(EUnitType::HeroChosen); Type++)
    {
        if(Get(Wizard, static_cast<EUnitType>(Type)).State == EHeroState::Dead)
        {
            Result.push_back(static_cast<EUnitType>(Type));
        }
    }
    return Result;
}


std::optional<EUnitType> FHeroSubsystem::PickRandom(FWizardId Wizard, EClass Class, bool bIsFree, int Fame)
{
    const int UsedFame = bIsFree ? FameForAll : Fame;
    const int AttemptCount = bIsFree ? AttemptsForPrisoner : AttemptsForHire;
    for(int Attempt = 0; Attempt < AttemptCount; Attempt++)
    {
        const EUnitType Type = RollType(Class);
        if(WouldJoin(Wizard, Type, UsedFame))
        {
            return Type;
        }
    }
    if(Class == EClass::Champion)
    {
        // Original bug: the attempts are not counted anew for any other hero, so there is only one.
        const EUnitType Type = RollType(EClass::Any);
        if(WouldJoin(Wizard, Type, UsedFame))
        {
            return Type;
        }
    }
    return std::nullopt;
}


EUnitType FHeroSubsystem::RollType(EClass Class)
{
    // The champions are the types from Unknown to Chaos Warrior. The Chosen is never picked.
    constexpr int FirstChampion = ToIndex(EUnitType::HeroUnknown);
    constexpr int Chosen = ToIndex(EUnitType::HeroChosen);
    switch(Class)
    {
        case EClass::Hero:
            return static_cast<EUnitType>(Random.Roll(FirstChampion) - 1);
        case EClass::Champion:
            return static_cast<EUnitType>(FirstChampion + Random.Roll(Chosen - FirstChampion) - 1);
        default:
            return static_cast<EUnitType>(Random.Roll(Chosen) - 1);
    }
}


bool FHeroSubsystem::WouldJoin(FWizardId Wizard, EUnitType Type, int Fame) const
{
    const auto HasBook = [this, Wizard](int Realm) { return Wizards.Get(Wizard).Books[static_cast<size_t>(Realm)] > 0; };

    const bool bHasBooks = std::all_of(NeededBooks.begin(), NeededBooks.end(),
        [&HasBook, Type](const FNeededBook & Needed) { return (Needed.Hero != Type) || HasBook(Needed.Realm); });
    const int NeededFame = (UnitTypes[ToSlot(Type)].Cost - 100) / 10;
    return (Get(Wizard, Type).State == EHeroState::Free) && bHasBooks && (NeededFame <= Fame);
}


bool FHeroSubsystem::HasDuplicateWizards() const
{
    std::vector<FWizardId> Ids;
    std::transform(AllHeroes.begin(), AllHeroes.end(), std::back_inserter(Ids), [](const FHeroesOfWizard & Heroes) { return Heroes.Wizard; });
    std::sort(Ids.begin(), Ids.end());
    return std::adjacent_find(Ids.begin(), Ids.end()) != Ids.end();
}


void FHeroSubsystem::Serialize(FArchive & Archive)
{
    Archive.Block("Heroes", 1, [&]
    {
        Archive << AllHeroes;
        Archive.Require(!HasDuplicateWizards());
    });
}


std::array<int, NUM_HERO_ITEM_SLOTS> GetItemSlots(int HeroType)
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


std::unique_ptr<IHeroes> CreateHeroes(const FUnitTypeTable & UnitTypes, const FHeroTypeTable & HeroTypes, const IWizards & Wizards, IRandom & Random)
{
    return std::make_unique<FHeroSubsystem>(UnitTypes, HeroTypes, Wizards, Random);
}
