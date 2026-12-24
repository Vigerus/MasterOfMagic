#include "TownBuildings.h"

#include <algorithm>
#include <cstddef>
#include <optional>

namespace
{

EBuildingState & GetState(FTown & Town, EBuilding Building)
{
    return Town.Buildings[static_cast<size_t>(ToIndex(Building))];
}


const FBuildingInfo & GetInfo(EBuilding Building, const FTownTables & Tables)
{
    return Tables.Buildings[static_cast<size_t>(ToIndex(Building))];
}


bool Contains(const std::array<EBuilding, 2> & Buildings, EBuilding Building)
{
    return std::find(Buildings.begin(), Buildings.end(), Building) != Buildings.end();
}


std::array<EBuilding, 2> GetNeeds(const FProduct & Product, const FTownTables & Tables, const FUnitTypeTable & UnitTypes)
{
    switch(Product.Kind)
    {
        case FProduct::EKind::Building: return GetInfo(Product.Building, Tables).Needs;
        case FProduct::EKind::Unit: return UnitTypes[static_cast<size_t>(ToIndex(Product.Unit))].Needs;
        default: return {EBuilding::None, EBuilding::None};
    }
}

} // namespace


bool HasAll(const FTown & Town, const std::array<EBuilding, 2> & Needed)
{
    return std::all_of(Needed.begin(), Needed.end(), [&Town](EBuilding Building) { return (Building == EBuilding::None) || Town.Has(Building); });
}


bool HasBuildingsFor(const FTown & Town, const FProduct & Product, const FTownTables & Tables, const FUnitTypeTable & UnitTypes)
{
    return HasAll(Town, GetNeeds(Product, Tables, UnitTypes));
}


bool NeedsBuilding(const FProduct & Product, EBuilding Building, const FTownTables & Tables, const FUnitTypeTable & UnitTypes)
{
    return Contains(GetNeeds(Product, Tables, UnitTypes), Building);
}


bool IsNeeded(const FTown & Town, EBuilding Building, const FTownTables & Tables)
{
    for(size_t Index = 0; Index < Tables.Buildings.size(); Index++)
    {
        if(Town.Has(static_cast<EBuilding>(Index)) && Contains(Tables.Buildings[Index].Needs, Building))
        {
            return true;
        }
    }
    return false;
}


EBuilding FindReasonToKeep(const FTown & Town, EBuilding Building, const FTownTables & Tables)
{
    for(size_t Index = 0; Index < Tables.Buildings.size(); Index++)
    {
        if(Town.Has(static_cast<EBuilding>(Index)) && Contains(Tables.Buildings[Index].Needs, Building))
        {
            // Original bug: instead of a replaced building it names the next one in the list that is not replaced, whatever that is.
            const auto Named = std::find_if(Town.Buildings.begin() + static_cast<std::ptrdiff_t>(Index), Town.Buildings.end(),
                [](EBuildingState State) { return State != EBuildingState::Replaced; });
            if(Named != Town.Buildings.end())
            {
                return static_cast<EBuilding>(Named - Town.Buildings.begin());
            }
        }
    }
    return EBuilding::None;
}


void Construct(FTown & Town, EBuilding Building, const FTownTables & Tables)
{
    EBuildingState & State = GetState(Town, Building);
    switch(State)
    {
        case EBuildingState::NotBuilt:
            State = EBuildingState::Built;
            if(const std::optional<EBuilding> Replaced = GetInfo(Building, Tables).Replaces)
            {
                GetState(Town, *Replaced) = EBuildingState::Replaced;
            }
            break;
        case EBuildingState::Replaced:
            State = EBuildingState::Built;
            break;
        default:
            // Original bug: work on a building that stands tears it down, and one that was removed in this turn does not come back.
            State = EBuildingState::Removed;
            break;
    }
    Town.BuildingCount++;
}


void ForgetRemoved(FTown & Town, const FTownTables & Tables)
{
    for(size_t Index = 0; Index < Town.Buildings.size(); Index++)
    {
        if(Town.Buildings[Index] == EBuildingState::Removed)
        {
            if(const std::optional<EBuilding> Replaced = Tables.Buildings[Index].Replaces)
            {
                GetState(Town, *Replaced) = EBuildingState::Built;
            }
            Town.Buildings[Index] = EBuildingState::NotBuilt;
        }
    }
}
