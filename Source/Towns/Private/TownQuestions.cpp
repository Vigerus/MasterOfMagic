// What others can ask about a town, without changing it

#include "TownSubsystem.h"

#include <algorithm>
#include <array>
#include <cstddef>

#include "HeroDefs.h"
#include "IUnits.h"
#include "IWizards.h"
#include "TownBuildings.h"
#include "TownDetails.h"
#include "TownValues.h"

namespace
{

struct FEnchantmentUpkeep
{
    ECityEnchantment Enchantment;
    int Mana;
};

// Dark Rituals cost nothing.
constexpr std::array EnchantmentUpkeeps =
{
    FEnchantmentUpkeep{ECityEnchantment::WallOfFire, 2}, FEnchantmentUpkeep{ECityEnchantment::ChaosRift, 10},
    FEnchantmentUpkeep{ECityEnchantment::EvilPresence, 4}, FEnchantmentUpkeep{ECityEnchantment::CursedLands, 2},
    FEnchantmentUpkeep{ECityEnchantment::Pestilence, 5}, FEnchantmentUpkeep{ECityEnchantment::CloudOfShadow, 3},
    FEnchantmentUpkeep{ECityEnchantment::Famine, 5}, FEnchantmentUpkeep{ECityEnchantment::FlyingFortress, 25},
    FEnchantmentUpkeep{ECityEnchantment::NatureWard, 5}, FEnchantmentUpkeep{ECityEnchantment::SorceryWard, 5},
    FEnchantmentUpkeep{ECityEnchantment::ChaosWard, 5}, FEnchantmentUpkeep{ECityEnchantment::LifeWard, 5},
    FEnchantmentUpkeep{ECityEnchantment::DeathWard, 5}, FEnchantmentUpkeep{ECityEnchantment::NaturesEye, 1},
    FEnchantmentUpkeep{ECityEnchantment::EarthGate, 5}, FEnchantmentUpkeep{ECityEnchantment::StreamOfLife, 8},
    FEnchantmentUpkeep{ECityEnchantment::GaiasBlessing, 3}, FEnchantmentUpkeep{ECityEnchantment::Inspirations, 2},
    FEnchantmentUpkeep{ECityEnchantment::Prosperity, 2}, FEnchantmentUpkeep{ECityEnchantment::AstralGate, 5},
    FEnchantmentUpkeep{ECityEnchantment::HeavenlyLight, 2}, FEnchantmentUpkeep{ECityEnchantment::Consecration, 8},
    FEnchantmentUpkeep{ECityEnchantment::WallOfDarkness, 5}, FEnchantmentUpkeep{ECityEnchantment::AltarOfBattle, 5}
};


int SumEnchantmentUpkeep(const FTown & Town, FWizardId Wizard)
{
    int Mana = 0;
    for(const FEnchantmentUpkeep & Upkeep : EnchantmentUpkeeps)
    {
        const FWizardId Caster = Town.Enchantments[static_cast<size_t>(ToIndex(Upkeep.Enchantment))];
        Mana += (Caster.IsValid() && (Caster == Wizard)) ? Upkeep.Mana : 0;
    }
    return Mana;
}


bool IsOtherWizardCasting(const FOverlandEnchantmentSet & Enchantments, EOverlandEnchantment Enchantment, FWizardId Owner)
{
    return Enchantments.Count(Enchantment) > (Enchantments.Has(Owner, Enchantment) ? 1 : 0);
}


bool WillHave(const FTown & Town, EBuilding Building, const std::vector<FProduct> & Queue)
{
    return (Building == EBuilding::None) || Town.Has(Building) || (std::find(Queue.begin(), Queue.end(), FProduct::Make(Building)) != Queue.end());
}


bool WillHaveAll(const FTown & Town, const std::array<EBuilding, 2> & Buildings, const std::vector<FProduct> & Queue)
{
    return std::all_of(Buildings.begin(), Buildings.end(), [&](EBuilding Building) { return WillHave(Town, Building, Queue); });
}


bool IsSoldier(EUnitType Type)
{
    return (ToIndex(Type) >= NUM_HERO_TYPES) && (Type < EUnitType::Count);
}


// Ships, casters and purifiers do not profit from iron and coal.
bool IsCheaperWithIron(const FUnitTypeInfo & Info)
{
    return ((Info.Abilities & UA_PURIFY) == 0) && (Info.TransportCapacity == 0) && ((Info.SpellAbilities & (USA_FIREBALL | USA_DOOMBOLT)) == 0);
}

} // namespace


FTownFacts FTownSubsystem::GetFacts(const FTown & Town, const FTownInput & Input) const
{
    FTownFacts Facts{Tables, FTownLand(Town.Position, Towns, Input.Map)};
    Facts.TradePercent = Input.Map.GetTradePercent(Town.Position) + GetRoadTradePercent(Town, Input.Map);
    if(Town.Owner.IsValid())
    {
        AddFactsAboutOwner(Facts, Town);
    }
    Facts.bHasJustCause = Input.Enchantments.Has(Town.Owner, EOverlandEnchantment::JustCause);
    Facts.bIsWasted = IsOtherWizardCasting(Input.Enchantments, EOverlandEnchantment::GreatWasting, Town.Owner);
    Facts.bIsBurned = IsOtherWizardCasting(Input.Enchantments, EOverlandEnchantment::Armageddon, Town.Owner);
    Facts.GarrisonCount = CountGarrison(Town);
    Facts.bIsManaShort = Input.bIsManaShort;
    Facts.bIsGoodMoon = Input.bIsGoodMoon;
    Facts.bIsBadMoon = Input.bIsBadMoon;
    Facts.bIsBooming = (Input.GrowingTown == Town.Id);
    Facts.Difficulty = Settings.Difficulty;
    Facts.Bonus = GetBonus(Town.Owner);
    return Facts;
}


void FTownSubsystem::AddFactsAboutOwner(FTownFacts & Facts, const FTown & Town) const
{
    const FWizard & Owner = Wizards.Get(Town.Owner);
    Facts.TaxRate = Owner.TaxRate;
    for(const int Count : Owner.Books)
    {
        Facts.BookCount += Count;
    }
    Facts.bHasLifeBooks = (Owner.Books[sbr_Life] != 0);
    Facts.bHasDeathBooks = (Owner.Books[sbr_Death] != 0);
    Facts.bHasHolyOrUnholyPower = Owner.HasRetort(ERetort::DivinePower) || Owner.HasRetort(ERetort::InfernalPower);
    if(const std::optional<FCapital> Capital = GetCapital(Town.Owner))
    {
        Facts.RulingRace = Capital->Race;
        Facts.bIsCapital = (Capital->Position == Town.Position);
    }
}


int FTownSubsystem::GetRoadTradePercent(const FTown & Town, const ITownMap & Map) const
{
    const std::vector<FMapPosition> Connected = Map.GetConnectedTowns(Town.Position);
    int Percent = 0;
    for(const FTown & Other : Towns)
    {
        if((Other.Id != Town.Id) && (std::find(Connected.begin(), Connected.end(), Other.Position) != Connected.end()))
        {
            Percent += (Other.Race == Town.Race) ? (Other.Population / 2) : Other.Population;
        }
    }
    return std::min(Percent, Town.Population * 3);
}


int FTownSubsystem::CountGarrison(const FTown & Town) const
{
    const std::vector<FUnitId> Present = Units.GetAt(Town.Position);
    return static_cast<int>(std::count_if(Present.begin(), Present.end(), [&](FUnitId Id)
    {
        const FUnit * Unit = Units.Find(Id);
        // The plane, because units in a tower are on both
        return (Unit != nullptr) && (Unit->Owner == Town.Owner) && (Unit->Position == Town.Position) && (Unit->Type < EUnitType::MagicSpirit);
    }));
}


FTownOutput FTownSubsystem::CalculateOutput(FCityId Town, const FTownInput & Input) const
{
    const FTown & Asked = Get(Town);
    return CalculateWork(Asked, GetFacts(Asked, Input)).Output;
}


int FTownSubsystem::GetRebels(FCityId Town, const FTownInput & Input) const
{
    const FTown & Asked = Get(Town);
    return CountRebels(Asked, GetFacts(Asked, Input));
}


int FTownSubsystem::GetMaximumPopulation(FCityId Town, const FTownInput & Input) const
{
    const FTown & Asked = Get(Town);
    return CalculateMaximumPopulation(Asked, GetFacts(Asked, Input));
}


int FTownSubsystem::GetMinimumFarmers(FCityId Town, const FTownInput & Input) const
{
    const FTown & Asked = Get(Town);
    return CountMinimumFarmers(Asked, GetFacts(Asked, Input));
}


FTownGrowth FTownSubsystem::GetPopulationGrowth(FCityId Town, const FTownInput & Input) const
{
    const FTown & Asked = Get(Town);
    return CalculateGrowth(Asked, GetFacts(Asked, Input));
}


FTownDetails FTownSubsystem::GetDetails(FCityId Town, ETownResource Resource, const FTownInput & Input) const
{
    const FTown & Asked = Get(Town);
    return CalculateDetails(Asked, Resource, GetFacts(Asked, Input));
}


FTownTotals FTownSubsystem::GetTotals(FWizardId Wizard) const
{
    FTownTotals Totals;
    for(const FTown & Town : Towns)
    {
        if(Town.Owner == Wizard)
        {
            const int SpareFood = Town.Output.Food - Town.Population;
            Totals.Gold += Town.Output.Gold - Town.Output.Upkeep;
            Totals.SpareFood += SpareFood;
            Totals.SpareFoodHalves += std::max(SpareFood, 0) / 2;
            Totals.Power += Town.Output.Power;
            Totals.Research += Town.Output.Research;
        }
    }
    return Totals;
}


int FTownSubsystem::GetEnchantmentUpkeep(FWizardId Wizard) const
{
    int Mana = 0;
    for(const FTown & Town : Towns)
    {
        Mana += SumEnchantmentUpkeep(Town, Wizard);
    }
    return Mana;
}


int FTownSubsystem::GetEnchantmentUpkeep(FCityId Town, FWizardId Wizard) const
{
    return SumEnchantmentUpkeep(Get(Town), Wizard);
}


bool FTownSubsystem::HasRequirements(const FTown & Town, const FProduct & Product, const std::vector<FProduct> & Queue) const
{
    switch(Product.Kind)
    {
        case FProduct::EKind::TradeGoods:
        case FProduct::EKind::Housing:
            return true;
        case FProduct::EKind::Repeat:
            return !Queue.empty() && (Queue.back().Kind == FProduct::EKind::Unit);
        case FProduct::EKind::Building:
        {
            if((Product.Building < EBuilding::Barracks) || (Product.Building >= EBuilding::Count))
            {
                return false;
            }
            const std::vector<EBuilding> & Forbidden = Tables.Races[static_cast<size_t>(ToIndex(Town.Race))].CannotBuild;
            return !WillHave(Town, Product.Building, Queue) && (std::find(Forbidden.begin(), Forbidden.end(), Product.Building) == Forbidden.end())
                && WillHaveAll(Town, Tables.Buildings[static_cast<size_t>(ToIndex(Product.Building))].Needs, Queue);
        }
        case FProduct::EKind::Unit:
        {
            if(!IsSoldier(Product.Unit))
            {
                return false;
            }
            const FUnitTypeInfo & Info = UnitTypes[static_cast<size_t>(ToIndex(Product.Unit))];
            return ((Info.Race == Town.Race) || (Info.Race == ERace::Any)) && WillHaveAll(Town, Info.Needs, Queue);
        }
        default:
            return false;
    }
}


bool FTownSubsystem::HasLandFor(const FTown & Town, const FProduct & Product, const ITownMap & Map) const
{
    if(Product.Kind != FProduct::EKind::Building)
    {
        return true;
    }
    const ETownTerrain Terrain = Tables.Buildings[static_cast<size_t>(ToIndex(Product.Building))].NeedsTerrain;
    switch(Terrain)
    {
        case ETownTerrain::None: return true;
        case ETownTerrain::Water: return HasWaterNearby(Town.Position, Map);
        default: return FTownLand(Town.Position, Towns, Map).HasTerrain(Terrain);
    }
}


bool FTownSubsystem::CanProduce(FCityId Town, const FProduct & Product, const std::vector<FProduct> & Queue, const FTownInput & Input) const
{
    const FTown & Asked = Get(Town);
    return HasRequirements(Asked, Product, Queue) && HasLandFor(Asked, Product, Input.Map);
}


bool FTownSubsystem::HasLandFor(FCityId Town, EBuilding Building, const ITownMap & Map) const
{
    return HasLandFor(Get(Town), FProduct::Make(Building), Map);
}


int FTownSubsystem::CalculateCost(const FTown & Town, const FProduct & Product, const FTownInput & Input) const
{
    constexpr int LowestPercent = 50;

    switch(Product.Kind)
    {
        case FProduct::EKind::TradeGoods:
            return Tables.Buildings[static_cast<size_t>(ToIndex(EBuilding::TradeGoods))].Cost;
        case FProduct::EKind::Housing:
            return Tables.Buildings[static_cast<size_t>(ToIndex(EBuilding::Housing))].Cost;
        case FProduct::EKind::Building:
            return Tables.Buildings[static_cast<size_t>(ToIndex(Product.Building))].Cost;
        case FProduct::EKind::Unit:
        {
            const FUnitTypeInfo & Info = UnitTypes[static_cast<size_t>(ToIndex(Product.Unit))];
            if(!IsCheaperWithIron(Info))
            {
                return Info.Cost;
            }
            const int Reduction = FTownLand(Town.Position, Towns, Input.Map).GetUnitCostReduction(GetMiners(Town));
            return (Info.Cost * std::max(100 - Reduction, LowestPercent)) / 100;
        }
        default:
            return 0;       // The original reads its cost from memory before the table.
    }
}


int FTownSubsystem::CalculateCostLeft(const FTown & Town, const FTownInput & Input) const
{
    return std::max(CalculateCost(Town, Town.Product, Input) - Town.Production, 0);
}


int FTownSubsystem::GetCost(FCityId Town, const FProduct & Product, const FTownInput & Input) const
{
    return CalculateCost(Get(Town), Product, Input);
}


int FTownSubsystem::GetCostToBuy(FCityId Town, const FTownInput & Input) const
{
    const FTown & Asked = Get(Town);
    const int CostLeft = CalculateCostLeft(Asked, Input);
    if(Asked.Production < 1)
    {
        return CostLeft * 4;
    }
    // Original bug: compares with half of what is left, not with half of the whole cost.
    return (Asked.Production < (CostLeft / 2)) ? (CostLeft * 3) : (CostLeft * 2);
}


FSellAnswer FTownSubsystem::CanSell(FCityId Town, EBuilding Building) const
{
    const FTown & Asked = Get(Town);
    if((Building < EBuilding::Barracks) || (Building >= EBuilding::Count)
        || (Asked.Buildings[static_cast<size_t>(ToIndex(Building))] != EBuildingState::Built))
    {
        return {ESellResult::NotThere, EBuilding::None, 0};
    }
    if(Asked.bHasSoldBuilding)
    {
        return {ESellResult::AlreadySoldOne, EBuilding::None, 0};
    }
    if(IsNeeded(Asked, Building, Tables))
    {
        return {ESellResult::NeededByBuilding, FindReasonToKeep(Asked, Building, Tables), 0};
    }

    const int Part = (Building == EBuilding::CityWalls) ? 6 : 3;
    const int Gold = std::max(Tables.Buildings[static_cast<size_t>(ToIndex(Building))].Cost / Part, 1);
    const bool bStopsProduct = NeedsBuilding(Asked.Product, Building, Tables, UnitTypes);
    return {bStopsProduct ? ESellResult::NeededByProduct : ESellResult::Possible, EBuilding::None, Gold};
}
