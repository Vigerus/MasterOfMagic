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


const FTown * FTownSubsystem::Find(FCityId Town) const
{
    const auto Found = FindTown(Towns, Town);
    return (Found != Towns.end()) ? &*Found : nullptr;
}


FTown & FTownSubsystem::Change(FCityId Town)
{
    const auto Found = FindTown(Towns, Town);
    assert((Found != Towns.end()) && "no town with this ID");
    if(Found == Towns.end())
    {
        Nowhere = FTown();
        return Nowhere;
    }
    return *Found;
}


std::vector<FCityId> FTownSubsystem::GetAll() const
{
    std::vector<FCityId> Result;
    std::transform(Towns.begin(), Towns.end(), std::back_inserter(Result), [](const FTown & Town) { return Town.Id; });
    return Result;
}


std::optional<FCityId> FTownSubsystem::FindAt(FMapPosition Position) const
{
    const auto Found = std::find_if(Towns.begin(), Towns.end(), [&Position](const FTown & Town) { return Town.Position == Position; });
    return (Found != Towns.end()) ? std::optional(Found->Id) : std::nullopt;
}


std::optional<FCapital> FTownSubsystem::GetCapital(FWizardId Wizard) const
{
    const auto Found = std::find_if(Capitals.begin(), Capitals.end(), [Wizard](const FCapital & Capital) { return Capital.Wizard == Wizard; });
    return (Found != Capitals.end()) ? std::optional(*Found) : std::nullopt;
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


void FTownSubsystem::Serialize(FArchive & Archive)
{
    Archive.Block("Towns", 1, [&] { Archive << Towns << Capitals; });
}


std::unique_ptr<ITowns> CreateTowns(const FTownTables &, const FUnitTypeTable &, const FGameSettings &, IWizards &, IUnits &, IRandom &, FIdGenerator & Ids,
    FGameEvents &)
{
    return std::make_unique<FTownSubsystem>(Ids);
}
