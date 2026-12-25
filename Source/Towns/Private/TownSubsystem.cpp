#include "TownSubsystem.h"

#include <algorithm>
#include <cassert>
#include <iterator>
#include <utility>


namespace
{

template<typename TTowns>
auto FindTown(TTowns & Towns, FCityId Id)
{
    return std::find_if(Towns.begin(), Towns.end(), [Id](const FTown & Town) { return Town.Id == Id; });
}


bool IsValidProduct(const FProduct & Product)
{
    switch(Product.Kind)
    {
        case FProduct::EKind::TradeGoods:
        case FProduct::EKind::Housing:
        case FProduct::EKind::Repeat:
        case FProduct::EKind::Undecided:
            return true;
        case FProduct::EKind::Building:
            return Product.Building >= EBuilding::Barracks;
        case FProduct::EKind::Unit:
            return true;
        default:
            return false;
    }
}

} // namespace


void FTown::Serialize(FArchive & Archive)
{
    Archive << Id << Name << Race << Position << Owner;
    Archive << Population << Growth << Size << Farmers;
    Archive << Buildings << BuildingCount << bHasSoldBuilding;
    Archive << Enchantments << NightshadeCount;
    Archive << Product << Production << Queue << Output << KnownBy;
    Archive.Require(Id.IsValid());
    Archive.Require((Population >= 0) && (Population <= MAX_CITY_POPULATION));
}


FTownSubsystem::FTownSubsystem(const FTownTables & InTables, const FUnitTypeTable & InUnitTypes, const FGameSettings & InSettings, IWizards & InWizards,
    IUnits & InUnits, IRandom & InRandom, FIdGenerator & InIds, FGameEvents & InEvents)
    : Tables(InTables)
    , UnitTypes(InUnitTypes)
    , Settings(InSettings)
    , Wizards(InWizards)
    , Units(InUnits)
    , Random(InRandom)
    , Ids(InIds)
    , Events(InEvents)
{
}


const FTown * FTownSubsystem::Find(FCityId Town) const
{
    const auto Position = FindTown(Towns, Town);
    return (Position != Towns.end()) ? &*Position : nullptr;
}


const FTown & FTownSubsystem::Get(FCityId Town) const
{
    const FTown * Asked = Find(Town);
    assert((Asked != nullptr) && "no town with this ID");
    return (Asked != nullptr) ? *Asked : Nowhere;
}


FTown & FTownSubsystem::Change(FCityId Town)
{
    const auto Position = FindTown(Towns, Town);
    assert((Position != Towns.end()) && "no town with this ID");
    if(Position == Towns.end())
    {
        Nowhere = FTown();
        return Nowhere;
    }
    return *Position;
}


std::vector<FCityId> FTownSubsystem::GetAll() const
{
    std::vector<FCityId> Result;
    std::transform(Towns.begin(), Towns.end(), std::back_inserter(Result), [](const FTown & Town) { return Town.Id; });
    return Result;
}


std::optional<FCityId> FTownSubsystem::FindAt(FMapPosition Position) const
{
    const auto Town = std::find_if(Towns.begin(), Towns.end(), [&Position](const FTown & Candidate) { return Candidate.Position == Position; });
    return (Town != Towns.end()) ? std::optional(Town->Id) : std::nullopt;
}


std::optional<FCapital> FTownSubsystem::GetCapital(FWizardId Wizard) const
{
    const auto Capital = std::find_if(Capitals.begin(), Capitals.end(), [Wizard](const FCapital & Candidate) { return Candidate.Wizard == Wizard; });
    return (Capital != Capitals.end()) ? std::optional(*Capital) : std::nullopt;
}


void FTownSubsystem::SetCapital(const FCapital & Capital)
{
    std::erase_if(Capitals, [&Capital](const FCapital & Old) { return Old.Wizard == Capital.Wizard; });
    Capitals.push_back(Capital);
}


void FTownSubsystem::SetName(FCityId Town, const std::string & Name)
{
    Change(Town).Name = Name;
}


void FTownSubsystem::SetEnchantment(FCityId Town, ECityEnchantment Enchantment, FWizardId Wizard)
{
    assert((Enchantment != ECityEnchantment::Nightshade) && "that is a number, not a wizard");
    Change(Town).Enchantments[static_cast<size_t>(ToIndex(Enchantment))] = Wizard;
}


void FTownSubsystem::SetNightshadeCount(FCityId Town, int Count)
{
    Change(Town).NightshadeCount = Count;
}


void FTownSubsystem::SetPopulation(FCityId Town, int Population, int Growth)
{
    assert((Population >= 0) && (Population <= MAX_CITY_POPULATION));
    FTown & Changed = Change(Town);
    Changed.Population = Population;
    Changed.Growth = Growth;
}


void FTownSubsystem::AddKnownBy(FCityId Town, FWizardId Wizard)
{
    std::vector<FWizardId> & KnownBy = Change(Town).KnownBy;
    if(std::find(KnownBy.begin(), KnownBy.end(), Wizard) == KnownBy.end())
    {
        KnownBy.insert(std::upper_bound(KnownBy.begin(), KnownBy.end(), Wizard), Wizard);
    }
}


std::vector<FCityId> FTownSubsystem::GetUndecided(FWizardId Wizard) const
{
    std::vector<FCityId> Result;
    for(const FTown & Town : Towns)
    {
        if((Town.Owner == Wizard) && !Town.IsOutpost() && (Town.Product.Kind == FProduct::EKind::Undecided))
        {
            Result.push_back(Town.Id);
        }
    }
    return Result;
}


void FTownSubsystem::SetLeader(FWizardId Wizard, ETownLeader Leader)
{
    assert(Wizard.IsValid() && "independent towns are always led by the computer");
    std::erase_if(Leaders, [Wizard](const FWizardLeader & Entry) { return Entry.Wizard == Wizard; });
    Leaders.push_back({Wizard, Leader});
}


ETownLeader FTownSubsystem::GetLeader(FWizardId Wizard) const
{
    if(!Wizard.IsValid())
    {
        return ETownLeader::Computer;
    }
    const auto Leader = std::find_if(Leaders.begin(), Leaders.end(), [Wizard](const FWizardLeader & Entry) { return Entry.Wizard == Wizard; });
    return (Leader != Leaders.end()) ? Leader->Leader : ETownLeader::Person;
}


void FTownSubsystem::SetBonus(FWizardId Wizard, const FTownBonus & Bonus)
{
    std::erase_if(Bonuses, [Wizard](const FWizardBonus & Entry) { return Entry.Wizard == Wizard; });
    Bonuses.push_back({Wizard, Bonus});
}


FTownBonus FTownSubsystem::GetBonus(FWizardId Wizard) const
{
    const auto Bonus = std::find_if(Bonuses.begin(), Bonuses.end(), [Wizard](const FWizardBonus & Entry) { return Entry.Wizard == Wizard; });
    return (Wizard.IsValid() && (Bonus != Bonuses.end())) ? Bonus->Bonus : FTownBonus();
}


void FTownSubsystem::Report(FTownReport::EKind Kind, const FTown & Town, const FProduct & Product) const
{
    FTownReport News;
    News.Kind = Kind;
    News.Owner = Town.Owner;
    News.Town = Town.Id;
    News.Name = Town.Name;
    News.Product = Product;
    Events.Broadcast(News);
}


void FTownSubsystem::TakeOver(std::vector<FTown> InTowns, std::vector<FCapital> InCapitals)
{
    Towns = std::move(InTowns);
    Capitals = std::move(InCapitals);
    for(const FTown & Town : Towns)
    {
        Ids.Reserve(Town.Id.GetValue());
    }
}


void FTownSubsystem::Overwrite(const FTown & Town)
{
    Change(Town.Id) = Town;
}


FCityId FTownSubsystem::Adopt(const FTown & Town)
{
    Towns.push_back(Town);
    Towns.back().Id = Ids.Create<FCityId>();
    return Towns.back().Id;
}


void FTownSubsystem::Forget(FCityId Town)
{
    std::erase_if(Towns, [Town](const FTown & Candidate) { return Candidate.Id == Town; });
}


bool FTownSubsystem::IsValid(const FTown & Town) const
{
    const bool bHasTownRace = static_cast<size_t>(ToIndex(Town.Race)) < Tables.Races.size();
    const bool bHasValidStates = std::all_of(Town.Buildings.begin(), Town.Buildings.end(),
        [](EBuildingState State) { return (State >= EBuildingState::NotBuilt) && (State <= EBuildingState::Removed); });
    const bool bHasValidQueue = (Town.Queue.size() <= MaximumQueueLength) && std::all_of(Town.Queue.begin(), Town.Queue.end(), IsValidProduct);
    return bHasTownRace && bHasValidStates && bHasValidQueue && IsValidProduct(Town.Product);
}


bool FTownSubsystem::IsValid() const
{
    std::vector<FCityId> SortedIds = GetAll();
    std::sort(SortedIds.begin(), SortedIds.end());
    const bool bHasDuplicateIds = std::adjacent_find(SortedIds.begin(), SortedIds.end()) != SortedIds.end();
    const bool bHasValidTowns = std::all_of(Towns.begin(), Towns.end(), [this](const FTown & Town) { return IsValid(Town); });
    const bool bHasValidCapitals = std::all_of(Capitals.begin(), Capitals.end(),
        [this](const FCapital & Capital) { return Capital.Wizard.IsValid() && (static_cast<size_t>(ToIndex(Capital.Race)) < Tables.Races.size()); });
    const bool bHasValidLeaders = std::all_of(Leaders.begin(), Leaders.end(), [](const FWizardLeader & Entry)
    {
        return Entry.Wizard.IsValid() && (Entry.Leader >= ETownLeader::Person) && (Entry.Leader <= ETownLeader::Computer);
    });
    return !bHasDuplicateIds && bHasValidTowns && bHasValidCapitals && bHasValidLeaders;
}


void FTownSubsystem::Serialize(FArchive & Archive)
{
    Archive.Block("Towns", 1, [&]
    {
        Archive << Towns << Capitals << Bonuses << Leaders;
        Archive.Require(IsValid());
    });
}


std::unique_ptr<ITowns> CreateTowns(const FTownTables & Tables, const FUnitTypeTable & UnitTypes, const FGameSettings & Settings, IWizards & Wizards,
    IUnits & Units, IRandom & Random, FIdGenerator & Ids, FGameEvents & Events)
{
    return std::make_unique<FTownSubsystem>(Tables, UnitTypes, Settings, Wizards, Units, Random, Ids, Events);
}
