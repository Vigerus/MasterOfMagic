#include "LairRewards.h"

#include <algorithm>
#include <iterator>
#include <numeric>

#include "IItems.h"
#include "ISpells.h"
#include "IUnits.h"
#include "IWizards.h"
#include "RandomGenerator.h"
#include "UnitDefs.h"

namespace
{

constexpr size_t MaxItems = 3;
constexpr int NoCostLimit = 0;
constexpr int SubstituteItemCost = 1200;
constexpr int SubstituteMana = 1000;

constexpr int MaxBooks = 12;        // with more than that there are only perks
constexpr size_t MaxPerks = 5;      // with more than that there are only books
constexpr int MaxPerkRolls = 100;

// Books and perks are paid with the SpecialCount of the lair.
constexpr int BookPoints = 1;

int GetPoints(EMagePerk Perk)
{
    switch(Perk)
    {
        case EMagePerk::Warlord:
        case EMagePerk::Channeler:
        case EMagePerk::DivinePower:
        case EMagePerk::Famous:
        case EMagePerk::InfernalPower: return 2;
        default: return 1;
    }
}

bool IsForbidden(const FWizard & Wizard, int Realm)
{
    return ((Realm == sbr_Life) && (Wizard.Books[sbr_Death] > 0)) || ((Realm == sbr_Death) && (Wizard.Books[sbr_Life] > 0));
}

bool HasAnyRealm(ELairType Type)
{
    return (Type == ELairType::Cave) || (Type == ELairType::MonsterLair);
}

} // namespace


FLairRewards::FLairRewards(IWizards & InWizards, IUnits & InUnits, IItems & InItems, ISpells & InSpells, IRandom & InRandom)
    : Wizards(InWizards)
    , Units(InUnits)
    , Items(InItems)
    , Spells(InSpells)
    , Random(InRandom)
{
}


FLairReward FLairRewards::Roll(FLair & Lair, FWizardId Wizard)
{
    const bool bHadMana = (Lair.Mana > 0);      // not counted when it only replaces a book

    FLairReward Reward;
    for(const int Value : Lair.ItemValues)
    {
        // Original bug: the value is used as the power of the item, not as the limit of its cost.
        Reward.Items.push_back(Items.CreateRandom(Value, Wizard, NoCostLimit));
    }

    if(Lair.SpellRarity > 0)
    {
        Reward.Spell = Spells.RollReward(Wizard, Lair.SpellRarity);
    }
    else if(Lair.SpecialCount > 0)
    {
        Reward.Specials = GiveSpecials(Lair, Wizard);
        if(Reward.Specials.empty())
        {
            ReplaceSpecials(Lair, Wizard, Reward);
        }
    }

    if(Lair.bHasPrisoner)
    {
        Reward.Prisoner = PickPrisoner(Lair, Wizard);
    }

    Reward.Gold = Lair.Gold;
    Reward.Mana = Lair.Mana;

    // Original bug: books and perks count once more together, even when there were none.
    const bool Parts[] = {Lair.Gold > 0, bHadMana, Reward.Spell.has_value() || (Lair.SpecialCount > 0), Reward.Prisoner.has_value()};
    Reward.PartCount = static_cast<int>(std::count(std::begin(Parts), std::end(Parts), true));
    Reward.PartCount += static_cast<int>(Reward.Items.size() + Reward.Specials.size());
    return Reward;
}


std::vector<FSpecialReward> FLairRewards::GiveSpecials(const FLair & Lair, FWizardId WizardId)
{
    std::vector<FSpecialReward> Specials;
    int Points = Lair.SpecialCount;
    while(Points > 0)
    {
        const FWizard & Wizard = Wizards.Get(WizardId);
        const bool bHasAllBooks = std::accumulate(Wizard.Books.begin(), Wizard.Books.end(), 0) > MaxBooks;
        const bool bHasAllPerks = Wizard.Perks.count() > MaxPerks;

        const bool bPrefersBook = (Random.Roll(100) < 75);
        if(bHasAllBooks && bHasAllPerks)
        {
            break;
        }

        if(bHasAllPerks || (bPrefersBook && !bHasAllBooks))
        {
            const int Realm = RollBookRealm(Lair.Type);
            if(!IsForbidden(Wizard, Realm))
            {
                Spells.GiveBook(WizardId, Realm);
                Specials.push_back(FSpecialReward{Realm, EMagePerk::None});
                Points -= BookPoints;
            }
            else if(bHasAllPerks && !HasAnyRealm(Lair.Type))
            {
                break;      // it would be the same forbidden book again and again
            }
        }
        else if(const std::optional<EMagePerk> Perk = RollPerk(Wizard, Points))
        {
            // Original bug: Famous should give 10 fame at once.
            Wizards.AddPerk(WizardId, *Perk);
            Specials.push_back(FSpecialReward{sbr_NONE, *Perk});
            Points -= GetPoints(*Perk);
        }
    }
    return Specials;
}


int FLairRewards::RollBookRealm(ELairType Type)
{
    switch(Type)
    {
        case ELairType::ChaosNode: return sbr_Chaos;
        case ELairType::SorceryNode: return sbr_Sorcery;

        case ELairType::Dungeon:
        case ELairType::Keep:
        case ELairType::Ruins: return sbr_Death;

        case ELairType::AncientTemple:
        case ELairType::FallenTemple: return sbr_Life;

        case ELairType::Cave:
        case ELairType::MonsterLair: return Random.Roll(5) - 1;

        // Original bug: towers have no realm of their own, so it is always Nature.
        default: return sbr_Nature;
    }
}


std::optional<EMagePerk> FLairRewards::RollPerk(const FWizard & Wizard, int Points)
{
    for(int Try = 0; Try < MaxPerkRolls; Try++)
    {
        // Original bug: Infernal and Divine Power do not look for books of the opposite realm.
        const EMagePerk Perk = static_cast<EMagePerk>(Random.Roll(NUM_MAGE_PERKS) - 1);
        if(!Wizard.HasPerk(Perk) && (Perk != EMagePerk::Myrran) && (GetPoints(Perk) <= Points))
        {
            return Perk;
        }
    }
    return std::nullopt;
}


void FLairRewards::ReplaceSpecials(FLair & Lair, FWizardId Wizard, FLairReward & Reward)
{
    if(Lair.ItemValues.size() < MaxItems)
    {
        Lair.ItemValues.push_back(0);
        Reward.Items.push_back(Items.CreateRandom(0, Wizard, SubstituteItemCost));
    }
    else
    {
        Lair.Mana += SubstituteMana;
    }
}


std::optional<EUnitType> FLairRewards::PickPrisoner(const FLair & Lair, FWizardId Wizard)
{
    if(Units.CountAt(Lair.Position, Wizard) >= MAX_STACK)
    {
        return std::nullopt;
    }
    // Picked first, because that takes random numbers also when there is no free slot.
    const std::optional<EUnitType> Hero = Units.PickPrisoner(Wizard);
    return Units.HasFreeHeroSlot(Wizard) ? Hero : std::nullopt;
}
