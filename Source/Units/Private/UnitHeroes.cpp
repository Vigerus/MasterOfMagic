#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <span>
#include <utility>

#include "IItems.h"
#include "IWizards.h"
#include "RandomGenerator.h"
#include "UnitLevels.h"
#include "UnitSubsystem.h"

namespace
{

constexpr int FirstTurnOfMercenaries = 30;
constexpr int MercenaryAttempts = 19;


bool IsItemSlot(int Slot)
{
    return (Slot >= 0) && (Slot < NUM_HERO_ITEMS);
}


const FHero * FindIn(std::span<const FHero> Heroes, EUnitType Type)
{
    const auto Found = std::find_if(Heroes.begin(), Heroes.end(), [Type](const FHero & Hero) { return Hero.Type == Type; });
    return (Found != Heroes.end()) ? &*Found : nullptr;
}


bool LivesOnMyrror(ERace Race)
{
    constexpr std::array MyrrorRaces = {ERace::Beastman, ERace::DarkElf, ERace::Draconian, ERace::Dwarf, ERace::Troll};
    return std::find(MyrrorRaces.begin(), MyrrorRaces.end(), Race) != MyrrorRaces.end();
}


// 1 to 3. For the level and for the number of units.
int RollMercenaryQuality(IRandom & Random, int Fame)
{
    const int Roll = Random.Roll(100) + Fame;
    if(Roll > 90)
    {
        return 3;
    }
    return (Roll > 60) ? 2 : 1;
}

} // namespace


const FHeroRoster & FUnitSubsystem::GetHeroes(FWizardId Wizard) const
{
    static const FHeroRoster NoHeroes;
    const auto Found = std::find_if(AllHeroes.begin(), AllHeroes.end(), [Wizard](const FHeroesOfWizard & Heroes) { return Heroes.Wizard == Wizard; });
    return (Found != AllHeroes.end()) ? Found->Roster : NoHeroes;
}


FHeroRoster & FUnitSubsystem::ChangeHeroes(FWizardId Wizard)
{
    const auto Found = std::find_if(AllHeroes.begin(), AllHeroes.end(), [Wizard](const FHeroesOfWizard & Heroes) { return Heroes.Wizard == Wizard; });
    return (Found != AllHeroes.end()) ? Found->Roster : AllHeroes.emplace_back(FHeroesOfWizard{Wizard, {}}).Roster;
}


void FUnitSubsystem::SetHeroes(FWizardId Wizard, FHeroRoster Heroes)
{
    assert(Wizard.IsValid());
    ChangeHeroes(Wizard) = std::move(Heroes);
}


std::optional<EUnitType> FUnitSubsystem::PickHero(FWizardId Wizard, EHeroClass Class, std::optional<int> Fame)
{
    return HeroUtils::PickRandom(GetHeroes(Wizard).GetCandidates(), Class, Wizards.Get(Wizard), Fame, UnitTypes, Random);
}


// What happens to the hero when the unit goes
void FUnitSubsystem::ReleaseHero(FUnit & Unit, EUnitLoss Loss)
{
    if(!Unit.Hero)
    {
        return;
    }
    const bool bIsChosen = (Unit.Type == EUnitType::HeroChosen);
    if((Loss == EUnitLoss::Dismissed) || bIsChosen)
    {
        for(const FItemId Item : Unit.Hero->Items)
        {
            if(Item.IsValid())
            {
                Items.Remove(Item);
            }
        }
    }

    if((Loss == EUnitLoss::Destroyed) && !bIsChosen)
    {
        ChangeHeroes(Unit.Owner).Lose(Unit.Type);
    }
    else
    {
        // Original bug: one who was killed should be dead. So he can come back, but not with Resurrection.
        UpdateBaseLevel(Unit);
        ChangeHeroes(Unit.Owner).Dismiss(Unit.Type, Unit.Hero->Name, Unit.Level, Unit.Experience);
    }
}


std::optional<int> FUnitSubsystem::FindFreeHeroSlot(FWizardId Wizard) const
{
    std::array<bool, NUM_HERO_SLOTS> bIsUsed = {};
    for(const FUnit & Unit : Units)
    {
        if(Unit.Hero && (Unit.Owner == Wizard))
        {
            bIsUsed[static_cast<size_t>(Unit.Hero->Slot)] = true;
        }
    }
    const auto Free = std::find(bIsUsed.begin(), bIsUsed.end(), false);
    return (Free != bIsUsed.end()) ? std::optional(static_cast<int>(Free - bIsUsed.begin())) : std::nullopt;
}


bool FUnitSubsystem::HasFreeHeroSlot(FWizardId Wizard) const
{
    return FindFreeHeroSlot(Wizard).has_value();
}


// What hiring and resurrecting have in common. The level is still missing, and the roster does not know him yet.
std::optional<FUnitId> FUnitSubsystem::AddHero(FWizardId Wizard, const FHero & Hero, FMapPosition Position)
{
    const std::optional<int> Slot = FindFreeHeroSlot(Wizard);
    if(!Slot)
    {
        return std::nullopt;
    }
    FNewUnit NewUnit;
    NewUnit.Type = Hero.Type;
    NewUnit.Owner = Wizard;
    NewUnit.Position = Position;
    const std::optional<FUnitId> Id = Create(NewUnit, FOverlandEnchantmentSet());
    if(Id)
    {
        FUnit & Unit = Units.back();
        Unit.Hero = FHeroGear{*Slot, Hero.Name, {}};
        Unit.bIsFinished = false;
        Unit.MovesLeft = Unit.Moves;
    }
    return Id;
}


std::optional<FUnitId> FUnitSubsystem::Hire(FWizardId Wizard, EUnitType Hero, FMapPosition Position)
{
    const FHero * Candidate = FindIn(GetHeroes(Wizard).GetCandidates(), Hero);
    const std::optional<FUnitId> Id = (Candidate != nullptr) ? AddHero(Wizard, *Candidate, Position) : std::nullopt;
    if(Id)
    {
        FUnit & Unit = Units.back();
        Unit.Level = std::min(Candidate->Level, HL_GRANDLORD);
        Unit.Experience = GetExperienceForLevel(Unit.Level);
        ChangeHeroes(Wizard).Hire(Hero, *Id);
    }
    return Id;
}


std::optional<FUnitId> FUnitSubsystem::Resurrect(FWizardId Wizard, EUnitType Hero, FMapPosition Position, const FOverlandEnchantmentSet & Enchantments)
{
    const FHero * Dead = FindIn(GetHeroes(Wizard).GetDead(), Hero);
    const std::optional<FUnitId> Id = (Dead != nullptr) ? AddHero(Wizard, *Dead, Position) : std::nullopt;
    if(Id)
    {
        FUnit & Unit = Units.back();
        Unit.Experience = Dead->Experience;
        UpdateLevel(Unit, Enchantments);
        ChangeHeroes(Wizard).Resurrect(Hero, *Id);
    }
    return Id;
}


void FUnitSubsystem::SetHeroName(FUnitId Hero, const std::string & Name)
{
    FUnit & Changed = Change(Hero);
    assert(Changed.Hero.has_value());
    if(Changed.Hero)
    {
        Changed.Hero->Name = Name;
    }
}


void FUnitSubsystem::SetHeroItem(FUnitId Hero, int Slot, FItemId Item)
{
    FUnit & Changed = Change(Hero);
    assert(Changed.Hero.has_value() && IsItemSlot(Slot));
    if(Changed.Hero && IsItemSlot(Slot))
    {
        Changed.Hero->Items[static_cast<size_t>(Slot)] = Item;
    }
}


std::optional<EUnitType> FUnitSubsystem::PickPrisoner(FWizardId Wizard)
{
    return PickHero(Wizard, EHeroClass::Hero, std::nullopt);
}


std::optional<FUnitId> FUnitSubsystem::AddPrisoner(FWizardId Wizard, EUnitType Hero, FMapPosition Position)
{
    return Hire(Wizard, Hero, Position);
}


bool FUnitSubsystem::IsMercenary(EUnitType Type, const std::array<bool, NUM_PLANES> & bHasPlace) const
{
    const FUnitTypeInfo & Info = UnitTypes[static_cast<size_t>(ToIndex(Type))];
    if(((Info.Abilities & (UA_FANTASTIC | UA_CREATEOUTPOST)) != 0) || ((Info.MoveFlags & MV_SAILING) != 0)
        || (Type < EUnitType::Trireme) || (Type == EUnitType::NomadMagicians))
    {
        return false;
    }
    if((Info.Race == ERace::Draconian) && (Info.RoadBuilding > 0))
    {
        return false;
    }
    return bHasPlace[LivesOnMyrror(Info.Race) ? MYRROR_PLANE : ARCANUS_PLANE];
}


std::optional<FMercenaryOffer> FUnitSubsystem::RollMercenaries(const FMercenaryInput & Input)
{
    std::array<bool, NUM_PLANES> bHasPlace = Input.bHasPlace;
    for(const FUnit & Unit : Units)
    {
        if(Unit.Owner == Input.Wizard)
        {
            bHasPlace[static_cast<size_t>(Unit.Position.Plane)] = true;
        }
    }

    FMercenaryOffer Offer;
    Offer.Level = RollMercenaryQuality(Random, Input.Fame);
    if(Input.Turn < FirstTurnOfMercenaries)
    {
        return std::nullopt;
    }
    // Original bug: tested before the cost is known. When it is too high, no attempt succeeds, but each rolls its type.
    const bool bIsTooExpensive = (Input.Turn / 2) < Input.LeftoverCost;
    for(int Attempt = 0; Attempt < MercenaryAttempts; Attempt++)
    {
        Offer.Type = static_cast<EUnitType>(Random.Roll(NUM_UNIT_TYPES) - 1);
        if(IsMercenary(Offer.Type, bHasPlace) && !bIsTooExpensive)
        {
            Offer.Count = RollMercenaryQuality(Random, Input.Fame);
            const int Cost = UnitTypes[static_cast<size_t>(ToIndex(Offer.Type))].Cost;
            Offer.Cost = ((Cost * (3 + Offer.Level)) / 2) * Offer.Count;
            return Offer;
        }
    }
    return std::nullopt;
}
