#include "TownLand.h"

#include <algorithm>
#include <cstdint>
#include <cstdlib>

#include "ITowns.h"
#include "WorldDefs.h"

namespace
{

constexpr int Radius = 2;

bool IsInArea(int OffsetX, int OffsetY)
{
    const bool bIsCorner = (std::abs(OffsetX) == Radius) && (std::abs(OffsetY) == Radius);
    return (std::abs(OffsetX) <= Radius) && (std::abs(OffsetY) <= Radius) && !bIsCorner;
}


FMapPosition MakePosition(int X, int Y, EPlane Plane)
{
    const int WrappedX = (X + WORLD_WIDTH) % WORLD_WIDTH;
    return FMapPosition{{static_cast<int16_t>(WrappedX), static_cast<int16_t>(Y)}, Plane};
}


// Those that could share a square with a town at Center
std::vector<FMapSquare> FindTownsInNearbyRows(FMapPosition Center, const std::vector<FTown> & Towns)
{
    std::vector<FMapSquare> Nearby;
    for(const FTown & Town : Towns)
    {
        if((Town.Position.Plane == Center.Plane) && (std::abs(Town.Position.Square.Y - Center.Square.Y) <= 2 * Radius))
        {
            Nearby.push_back(Town.Position.Square);
        }
    }
    return Nearby;
}


bool IsWorkedByMany(FMapSquare Square, const std::vector<FMapSquare> & Towns)
{
    // Original bug: without the squares a town has across the left or right edge of the map
    const auto WorksHere = [Square](FMapSquare Town) { return IsInArea(Square.X - Town.X, Square.Y - Town.Y); };
    return std::count_if(Towns.begin(), Towns.end(), WorksHere) > 1;
}


// Original bug: gold, power and weapons are only found where there is no wild game or nightshade on top.
EMineral GetOpenMineral(const FTownSquare & Square)
{
    return (Square.bHasWildGame || Square.bHasNightshade) ? EMineral::None : static_cast<EMineral>(Square.Mineral);
}


int GetGoldOf(EMineral Mineral)
{
    switch(Mineral)
    {
        case EMineral::Silver: return 2;
        case EMineral::Gold: return 3;
        case EMineral::Gems: return 5;
        default: return 0;
    }
}


int GetPowerOf(EMineral Mineral)
{
    switch(Mineral)
    {
        case EMineral::Mithril: return 1;
        case EMineral::Adamantium: return 2;
        case EMineral::Quork: return 3;
        case EMineral::Crysx: return 5;
        default: return 0;
    }
}


int GetCostReductionOf(EMineral Mineral)
{
    switch(Mineral)
    {
        case EMineral::Iron: return 5;
        case EMineral::Coal: return 10;
        default: return 0;
    }
}


int AddMinersBonus(int Yield, const FMiners & Miners)
{
    const int Dug = Miners.bAreDwarves ? (Yield * 2) : Yield;
    return Miners.bHaveGuild ? ((Dug * 3) / 2) : Dug;
}

} // namespace


FTownLand::FTownLand(FMapPosition Center, const std::vector<FTown> & AllTowns, const ITownMap & Map)
{
    const std::vector<FMapSquare> Nearby = FindTownsInNearbyRows(Center, AllTowns);
    for(int OffsetY = -Radius; OffsetY <= Radius; OffsetY++)
    {
        const int Y = Center.Square.Y + OffsetY;
        if((Y < 0) || (Y >= WORLD_HEIGHT))
        {
            continue;
        }
        for(int OffsetX = -Radius; OffsetX <= Radius; OffsetX++)
        {
            if(!IsInArea(OffsetX, OffsetY))
            {
                continue;
            }
            const FMapPosition Position = MakePosition(Center.Square.X + OffsetX, Y, Center.Plane);
            const FTownSquare Square = Map.GetSquare(Position);
            if(!Square.bIsCorrupted)
            {
                Squares.push_back({Position.Square, Square, IsWorkedByMany(Position.Square, Nearby)});
            }
        }
    }
}


template<typename TGetYield>
int FTownLand::Sum(TGetYield GetYield) const
{
    int Total = 0;
    for(const FWorkedSquare & Square : Squares)
    {
        const int Yield = GetYield(Square.Land);
        Total += Square.bIsShared ? (Yield / 2) : Yield;
    }
    return Total;
}


int FTownLand::GetFoodQuarters() const
{
    return Sum([](const FTownSquare & Square) { return Square.FoodHalves; });
}


int FTownLand::GetWildGameFood() const
{
    return Sum([](const FTownSquare & Square) { return Square.bHasWildGame ? 2 : 0; });
}


int FTownLand::GetProductionPercent(bool bHasGaiasBlessing) const
{
    return Sum([bHasGaiasBlessing](const FTownSquare & Square)
    {
        return (Square.bIsForest && bHasGaiasBlessing) ? (Square.ProductionPercent * 2) : Square.ProductionPercent;
    });
}


int FTownLand::GetGold(const FMiners & Miners) const
{
    return Sum([&Miners](const FTownSquare & Square) { return AddMinersBonus(GetGoldOf(GetOpenMineral(Square)), Miners); });
}


int FTownLand::GetPower(const FMiners & Miners) const
{
    return Sum([&Miners](const FTownSquare & Square) { return AddMinersBonus(GetPowerOf(GetOpenMineral(Square)), Miners); });
}


int FTownLand::GetGoldFrom(EMineral Mineral, const FMiners & Miners) const
{
    const int Yield = AddMinersBonus(GetGoldOf(Mineral), Miners);
    return Sum([Mineral, Yield](const FTownSquare & Square) { return (GetOpenMineral(Square) == Mineral) ? Yield : 0; });
}


int FTownLand::GetPowerFrom(EMineral Mineral, const FMiners & Miners) const
{
    const int Yield = AddMinersBonus(GetPowerOf(Mineral), Miners);
    return Sum([Mineral, Yield](const FTownSquare & Square) { return (GetOpenMineral(Square) == Mineral) ? Yield : 0; });
}


int FTownLand::GetUnitCostReduction(const FMiners & Miners) const
{
    // Original bug: a Miners' Guild doubles it instead of adding 50 %.
    const int Factor = (Miners.bAreDwarves ? 2 : 1) * (Miners.bHaveGuild ? 2 : 1);
    return Sum([Factor](const FTownSquare & Square) { return GetCostReductionOf(static_cast<EMineral>(Square.Mineral)) * Factor; });
}


bool FTownLand::HasMineral(EMineral Mineral) const
{
    return std::any_of(Squares.begin(), Squares.end(), [Mineral](const FWorkedSquare & Square) { return GetOpenMineral(Square.Land) == Mineral; });
}


bool FTownLand::HasTerrain(ETownTerrain Terrain) const
{
    return std::any_of(Squares.begin(), Squares.end(), [Terrain](const FWorkedSquare & Square) { return Square.Land.Terrain == Terrain; });
}


bool HasWaterNearby(FMapPosition Center, const ITownMap & Map)
{
    // Original bug: a town in the top row looks at the rows 0 to 2.
    const int FirstY = std::max(Center.Square.Y - 1, 0);
    for(int Y = FirstY; Y < std::min(FirstY + 3, WORLD_HEIGHT); Y++)
    {
        for(int X = Center.Square.X - 1; X <= Center.Square.X + 1; X++)
        {
            if(Map.GetSquare(MakePosition(X, Y, Center.Plane)).Terrain == ETownTerrain::Water)
            {
                return true;
            }
        }
    }
    return false;
}
