#include "TownValues.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>

#include "TownFacts.h"

namespace
{

struct FBuildingYield
{
    EBuilding Building;
    int Amount;
};

constexpr std::array ResearchYields =
{
    FBuildingYield{EBuilding::Library, 2}, FBuildingYield{EBuilding::SagesGuild, 3}, FBuildingYield{EBuilding::University, 5},
    FBuildingYield{EBuilding::WizardsGuild, 8}
};

constexpr std::array ReligiousPower =
{
    FBuildingYield{EBuilding::Shrine, 1}, FBuildingYield{EBuilding::Temple, 2}, FBuildingYield{EBuilding::Parthenon, 3},
    FBuildingYield{EBuilding::Cathedral, 4}
};

constexpr std::array ReligiousCalm =
{
    FBuildingYield{EBuilding::Shrine, 1}, FBuildingYield{EBuilding::Temple, 1}, FBuildingYield{EBuilding::Parthenon, 1},
    FBuildingYield{EBuilding::Cathedral, 1}
};

constexpr std::array ProductionPercents =
{
    FBuildingYield{EBuilding::ForestersGuild, 25}, FBuildingYield{EBuilding::Sawmill, 25}, FBuildingYield{EBuilding::MinersGuild, 50},
    FBuildingYield{EBuilding::MechaniciansGuild, 50}
};

constexpr std::array GoldPercents =
{
    FBuildingYield{EBuilding::Marketplace, 50}, FBuildingYield{EBuilding::Bank, 50}, FBuildingYield{EBuilding::MerchantsGuild, 100}
};

constexpr std::array HousingPercents =
{
    FBuildingYield{EBuilding::Sawmill, 10}, FBuildingYield{EBuilding::BuildersHall, 15}
};

// Food that needs no farmers. It also lets a town grow faster.
constexpr std::array StoredFood =
{
    FBuildingYield{EBuilding::Granary, 2}, FBuildingYield{EBuilding::FarmersMarket, 3}
};


template<size_t TCount>
int SumOfBuildings(const FTown & Town, const std::array<FBuildingYield, TCount> & Yields)
{
    int Sum = 0;
    for(const FBuildingYield & Yield : Yields)
    {
        Sum += Town.Has(Yield.Building) ? Yield.Amount : 0;
    }
    return Sum;
}


// The original keeps these values in one byte, and more than 255 starts again at 0.
int WrapByte(int Value)
{
    return static_cast<uint8_t>(Value);
}


int GetPercent(int Value, int Percent)
{
    return (Value * Percent) / 100;
}


bool IsBuilt(const FTown & Town, EBuilding Building)
{
    return Town.Buildings[static_cast<size_t>(ToIndex(Building))] == EBuildingState::Built;
}


int GetFoodPerFarmer(const FTown & Town)
{
    return ((Town.Race == ERace::Halfling) || Town.Has(EBuilding::AnimistsGuild)) ? 3 : 2;
}


int CalculateFarmedFood(const FTown & Town, int Farmers, int FoodOfLand)
{
    int Food = Farmers * GetFoodPerFarmer(Town);
    Food += Town.Has(EBuilding::ForestersGuild) ? 2 : 0;
    if(Town.Has(ECityEnchantment::Famine))
    {
        Food /= 2;
    }
    // More than the land gives counts only half.
    return (Food > FoodOfLand) ? (FoodOfLand + ((Food - FoodOfLand) / 2)) : Food;
}


int CalculateFood(const FTown & Town, const FTownFacts & Facts, int Farmers)
{
    return CalculateFarmedFood(Town, Farmers, CalculateFoodOfLand(Town, Facts.Land)) + SumOfBuildings(Town, StoredFood) + Facts.Land.GetWildGameFood();
}


int CalculateProductionPercent(const FTown & Town, const FTownFacts & Facts)
{
    return 100 + Facts.Land.GetProductionPercent(Town.Has(ECityEnchantment::GaiasBlessing)) + SumOfBuildings(Town, ProductionPercents)
        + (Town.Has(ECityEnchantment::Inspirations) ? 100 : 0);
}


int CalculateProduction(const FTown & Town, const FTownFacts & Facts, int Workers, int Farmers)
{
    const bool bWorksHard = (Town.Race == ERace::Dwarf) || (Town.Race == ERace::Klackon);
    const int Halves = (Workers * (bWorksHard ? 6 : 4)) + Farmers;
    const int Production = GetPercent((Halves + 1) / 2, CalculateProductionPercent(Town, Facts));
    return Town.Has(ECityEnchantment::CursedLands) ? ((Production + 1) / 2) : Production;
}


int CalculateTradePercent(const FTown & Town, const FTownFacts & Facts)
{
    const int Percent = Facts.TradePercent + ((Town.Race == ERace::Nomad) ? 50 : 0);
    return std::min(Percent, Town.Population * 3);
}


int CalculateTaxes(const FTown & Town, const FTownFacts & Facts, int Rebels)
{
    const int Citizens = Town.Population - Rebels;
    const int Taxes = Town.Owner.IsValid() ? ((Citizens * Facts.TaxRate) / 2) : Citizens;
    return (Town.Race == ERace::Dwarf) ? (Taxes * 2) : Taxes;
}


int CalculateGold(const FTown & Town, const FTownFacts & Facts, int Rebels, int Production)
{
    constexpr int Limit = 255;

    const int Percent = 100 + CalculateTradePercent(Town, Facts) + SumOfBuildings(Town, GoldPercents) + (Town.Has(ECityEnchantment::Prosperity) ? 100 : 0);
    const int Gold = GetPercent(CalculateTaxes(Town, Facts, Rebels) + Facts.Land.GetGold(GetMiners(Town)), Percent);
    const int SoldGoods = (Town.Product.Kind == FProduct::EKind::TradeGoods) ? (Production / 2) : 0;
    return std::min(Gold + SoldGoods, Limit);
}


int CalculateUpkeep(const FTown & Town, const FTownTables & Tables)
{
    int Upkeep = 0;
    for(size_t Index = 0; Index < Tables.Buildings.size(); Index++)
    {
        Upkeep += Town.Has(static_cast<EBuilding>(Index)) ? Tables.Buildings[Index].Upkeep : 0;
    }
    return Upkeep;
}


int CalculatePowerOfReligion(const FTown & Town, const FTownFacts & Facts)
{
    const int Percent = (Facts.bHasHolyOrUnholyPower ? 150 : 100) * (Town.Has(ECityEnchantment::DarkRituals) ? 2 : 1);
    return GetPercent(SumOfBuildings(Town, ReligiousPower), Percent);
}


int CalculatePowerOfPeople(const FTown & Town)
{
    switch(Town.Race)
    {
        case ERace::DarkElf:
            return Town.Population;
        case ERace::HighElf:
        case ERace::Beastman:
        case ERace::Draconian:
            return Town.Population / 2;
        default:
            return 0;
    }
}


int CalculatePowerOfCapital(const FTown & Town, const FTownFacts & Facts)
{
    constexpr int PowerOnMyrror = 5;
    return Facts.bIsCapital ? (Facts.BookCount + ((Town.Position.Plane == EPlane::Myrror) ? PowerOnMyrror : 0)) : 0;
}


int CalculatePower(const FTown & Town, const FTownFacts & Facts)
{
    if(Facts.bIsManaShort)
    {
        return 0;
    }
    const int Religion = CalculatePowerOfReligion(Town, Facts);
    const int GuildPower = (Town.Has(EBuilding::AnimistsGuild) ? 3 : 0) + (Town.Has(EBuilding::WizardsGuild) ? 3 : 0);
    int Power = Religion + GuildPower + CalculatePowerOfPeople(Town) + CalculatePowerOfCapital(Town, Facts) + Facts.Land.GetPower(GetMiners(Town));

    // A wizard with both kinds of books wins and loses at once.
    Power += (Facts.bIsGoodMoon && Facts.bHasLifeBooks) ? Religion : 0;
    Power -= (Facts.bIsGoodMoon && Facts.bHasDeathBooks) ? (Religion / 2) : 0;
    Power += (Facts.bIsBadMoon && Facts.bHasDeathBooks) ? Religion : 0;
    Power -= (Facts.bIsBadMoon && Facts.bHasLifeBooks) ? (Religion / 2) : 0;
    return Power;
}


FTownOutput AddBonus(const FTownOutput & Output, const FTownBonus & Bonus)
{
    // Original bug: the bonus often makes less of a lot, because the result is a byte again.
    FTownOutput Result;
    Result.Food = WrapByte(GetPercent(Output.Food, Bonus.Food));
    Result.Production = WrapByte(GetPercent(Output.Production, Bonus.Production));
    Result.Gold = WrapByte(GetPercent(Output.Gold, Bonus.Gold));
    Result.Upkeep = WrapByte(GetPercent(Output.Upkeep, Bonus.Upkeep));
    Result.Research = WrapByte(GetPercent(Output.Research, Bonus.Research));
    Result.Power = WrapByte(GetPercent(Output.Power, Bonus.Power));
    return Result;
}


// Original bug: when there are more farmers and rebels than people, everybody becomes a farmer.
int CorrectFarmers(int Farmers, int Rebels, int Population)
{
    return ((Farmers + Rebels) > Population) ? Population : std::max(Farmers, 0);
}


int CountCalmPeople(const FTown & Town, const FTownFacts & Facts)
{
    int Calm = 0;
    if(!Town.Has(ECityEnchantment::EvilPresence) || Facts.bHasDeathBooks)
    {
        const int Religion = SumOfBuildings(Town, ReligiousCalm);
        Calm += Facts.bHasHolyOrUnholyPower ? (Religion + (Religion / 2)) : Religion;
    }
    // Original bug: these two do not count once they are replaced.
    Calm += IsBuilt(Town, EBuilding::Oracle) ? 2 : 0;
    Calm += IsBuilt(Town, EBuilding::AnimistsGuild) ? 1 : 0;

    // Original bug: they do not add to the unrest, but replace all that calmed the people so far.
    if(Facts.bIsWasted)
    {
        Calm = -1;
    }
    if(Facts.bIsBurned)
    {
        Calm = -2;
    }

    Calm -= Town.Has(ECityEnchantment::DarkRituals) ? 1 : 0;
    Calm -= Town.Has(ECityEnchantment::Pestilence) ? 2 : 0;
    Calm -= Town.Has(ECityEnchantment::CursedLands) ? 1 : 0;
    Calm += Facts.bHasJustCause ? 1 : 0;
    Calm += Town.Has(ECityEnchantment::GaiasBlessing) ? 2 : 0;
    return Calm + (Facts.GarrisonCount / 2);
}


int GetUnrestPercent(const FTown & Town, const FTownFacts & Facts)
{
    const std::vector<int> & UnrestUnderRace = Facts.Tables.Races[static_cast<size_t>(ToIndex(Facts.RulingRace))].Unrest;
    return (UnrestUnderRace[static_cast<size_t>(ToIndex(Town.Race))] * 10) + Facts.Tables.TaxUnrest[static_cast<size_t>(Facts.TaxRate)]
        + (Town.Has(ECityEnchantment::Famine) ? 25 : 0);
}


int CalculateBaseGrowth(const FTown & Town, const FTownFacts & Facts, int MaximumPopulation)
{
    int Growth = ((MaximumPopulation - Town.Population + 1) / 2) + Facts.Tables.Races[static_cast<size_t>(ToIndex(Town.Race))].PopulationGrowth
        + SumOfBuildings(Town, StoredFood);
    Growth *= Town.Has(ECityEnchantment::StreamOfLife) ? 2 : 1;
    Growth *= Facts.bIsBooming ? 2 : 1;
    return Growth;
}


int CalculateHousingPercent(const FTown & Town, int Rebels, int Farmers)
{
    constexpr int PercentForFirstCitizen = 50;

    const int Workers = Town.Population - Rebels - Farmers;
    const int PercentOfWorkers = (Workers * 100) / Town.Population;
    return ((Town.Population == 1) ? PercentForFirstCitizen : PercentOfWorkers) + SumOfBuildings(Town, HousingPercents);
}


int AddOwnersGrowth(const FTown & Town, const FTownFacts & Facts, int Growth)
{
    if(!Town.Owner.IsValid())
    {
        const int Limit = (Facts.Difficulty + 1) * 2;
        return (Town.Population >= Limit) ? 0 : (Growth / 2);
    }
    return GetPercent(Growth, Facts.Bonus.PopulationGrowth);
}

} // namespace


FMiners GetMiners(const FTown & Town)
{
    return FMiners{Town.Race == ERace::Dwarf, Town.Has(EBuilding::MinersGuild)};
}


int CalculateFoodOfLand(const FTown & Town, const FTownLand & Land)
{
    const int Quarters = Land.GetFoodQuarters();
    return (Town.Has(ECityEnchantment::GaiasBlessing) ? ((Quarters * 3) / 2) : Quarters) / 4;
}


int CalculateMaximumPopulation(const FTown & Town, const FTownFacts & Facts)
{
    // Original bug: without the food of a Foresters' Guild
    const int FoodOfLand = CalculateFoodOfLand(Town, Facts.Land);
    return (Town.Has(ECityEnchantment::Famine) ? (FoodOfLand / 2) : FoodOfLand) + SumOfBuildings(Town, StoredFood) + Facts.Land.GetWildGameFood();
}


int CountMinimumFarmers(const FTown & Town, const FTownFacts & Facts)
{
    const int NeededFood = Town.Population - Facts.Land.GetWildGameFood() - SumOfBuildings(Town, StoredFood);
    if(NeededFood <= 0)
    {
        return 0;
    }
    const int FoodOfLand = CalculateFoodOfLand(Town, Facts.Land);
    int Farmers = 1;
    while((Farmers < Town.Population) && (CalculateFarmedFood(Town, Farmers, FoodOfLand) < NeededFood))
    {
        Farmers++;
    }
    return Farmers;
}


int CountRebels(const FTown & Town, const FTownFacts & Facts)
{
    if(Town.Has(ECityEnchantment::StreamOfLife))
    {
        return 0;
    }
    const int AngryPeople = GetPercent(Town.Population, GetUnrestPercent(Town, Facts));
    return std::clamp(AngryPeople - CountCalmPeople(Town, Facts), 0, Town.Population);
}


FTownWork CalculateWork(const FTown & Town, const FTownFacts & Facts)
{
    FTownWork Work;
    Work.Farmers = Town.Farmers;
    Work.Output.Upkeep = WrapByte(CalculateUpkeep(Town, Facts.Tables));
    if(!Town.IsOutpost())
    {
        const int Farmers = std::min(Town.Farmers, Town.Population);
        const int Rebels = CountRebels(Town, Facts);
        const int Workers = Town.Population - Farmers - Rebels;     // Original bug: less than 0 when the farmers need a correction
        Work.Farmers = CorrectFarmers(Farmers, Rebels, Town.Population);

        Work.Output.Food = WrapByte(CalculateFood(Town, Facts, Farmers));
        Work.Output.Production = WrapByte(CalculateProduction(Town, Facts, Workers, Work.Farmers));
        Work.Output.Gold = WrapByte(CalculateGold(Town, Facts, Rebels, Work.Output.Production));
        if(Town.Owner.IsValid())
        {
            Work.Output.Research = SumOfBuildings(Town, ResearchYields);
            Work.Output.Power = WrapByte(CalculatePower(Town, Facts));
        }
    }
    Work.Output = AddBonus(Work.Output, Facts.Bonus);
    return Work;
}


FTownGrowth CalculateGrowth(const FTown & Town, const FTownFacts & Facts)
{
    const int MaximumPopulation = CalculateMaximumPopulation(Town, Facts);
    // Original bug: a town with exactly the maximum does not starve.
    if(Town.IsOutpost() || (Town.Population == MaximumPopulation))
    {
        return {0, Town.Farmers};
    }
    if(MaximumPopulation == 0)
    {
        return {-Town.Population, Town.Farmers};
    }
    if(Town.Output.Food < Town.Population)
    {
        return {(Town.Output.Food - Town.Population) * 5, Town.Farmers};
    }
    if(Town.Population >= MAX_CITY_POPULATION)
    {
        return {0, Town.Farmers};
    }

    FTownGrowth Result{0, Town.Farmers};
    int Percent = 100 - (Town.Has(ECityEnchantment::DarkRituals) ? 25 : 0);
    if(Town.Product.Kind == FProduct::EKind::Housing)
    {
        const int Rebels = CountRebels(Town, Facts);
        // The original does not count the rebels of a single citizen.
        Result.Farmers = (Town.Population > 1) ? CorrectFarmers(Town.Farmers, Rebels, Town.Population) : Town.Farmers;
        Percent += CalculateHousingPercent(Town, Rebels, Result.Farmers);
    }
    const int Growth = GetPercent(CalculateBaseGrowth(Town, Facts, MaximumPopulation), Percent);
    Result.Growth = std::max(AddOwnersGrowth(Town, Facts, Growth), 0);
    return Result;
}
