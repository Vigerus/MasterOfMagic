#include "MovementRules.h"

#include <algorithm>
#include <cstdint>

#include "BattleHelpers.h"
#include "Walls.h"

namespace
{

constexpr uint8_t Impassable = 255;
constexpr int MovesForTeleport = 2;
constexpr int ReachOfTeleport = 20;
constexpr FBattleSquare Middle = {6, 11};
constexpr FBattleSquare Gate = {8, 12};
constexpr int Last = BattleTownSize - 1;


bool CanTeleport(const FBattleUnit & Unit)
{
    return Has(Unit.Values.MoveFlags, MV_TELEPORT | MV_MERGING);
}


FBattleMoveCosts GetTerrainCosts(const FBattleTerrain & Terrain, uint32_t MoveFlags)
{
    if(Has(MoveFlags, MV_TELEPORT | MV_MERGING | MV_FLYING))
    {
        return Terrain.Air;
    }
    if(Has(MoveFlags, MV_SWIMMING))
    {
        FBattleMoveCosts Costs;
        std::transform(Terrain.Ground.begin(), Terrain.Ground.end(), Terrain.Water.begin(), Costs.begin(), [](uint8_t Ground, uint8_t Water) { return std::min(Ground, Water); });
        return Costs;
    }
    // Foresters and mountaineers walk like all others.
    const bool bIsShip = Has(MoveFlags, MV_SAILING) && !Has(MoveFlags, MV_FORESTER | MV_MOUNTAINEER);
    return bIsShip ? Terrain.Water : Terrain.Ground;
}


bool IsIntact(const FBattleField & Field, int X, int Y)
{
    return Field.Walls[static_cast<size_t>(Y)][static_cast<size_t>(X)] == EWallState::Intact;
}


// A unit in the town can not leave the squares with a wall, and one outside can not enter them. The way is through the gate or a broken wall.
void BlockWalls(FBattleMoveCosts & Costs, const FBattleField & Field, bool bIsInTown)
{
    const auto Block = [&Costs](int X, int Y) { Costs[FBattleSquare{static_cast<int16_t>(BattleTownX + X), static_cast<int16_t>(BattleTownY + Y)}.ToIndex()] = Impassable; };
    for(int Y = 0; Y < BattleTownSize; Y++)
    {
        for(int X = 0; X < BattleTownSize; X++)
        {
            const bool bIsGate = (FBattleSquare{static_cast<int16_t>(BattleTownX + X), static_cast<int16_t>(BattleTownY + Y)} == Gate);
            if(!Field.bHasFlyingFortress && (bIsGate || !IsIntact(Field, X, Y)))
            {
                continue;
            }
            if(!bIsInTown)
            {
                Block(X, Y);
                continue;
            }
            const int OutX = (X == 0) ? -1 : ((X == Last) ? (Last + 1) : X);
            const int OutY = (Y == 0) ? -1 : ((Y == Last) ? (Last + 1) : Y);
            if(OutX != X)
            {
                Block(OutX, Y);
            }
            if(OutY != Y)
            {
                Block(X, OutY);
            }
            if((OutX != X) && (OutY != Y))
            {
                Block(OutX, OutY);
            }
        }
    }
}

} // namespace


FBattleMoveCosts MovementRules::GetCosts(const FBattleState & State, size_t Unit)
{
    const FBattleField & Field = State.Field;
    const FBattleUnit & Mover = State.Units[Unit];
    FBattleMoveCosts Costs = GetTerrainCosts(Field.Terrain, Mover.Values.MoveFlags);
    for(const FBattleUnit & Other : State.Units)
    {
        if(Other.State == EBattleUnitState::Active)
        {
            Costs[Other.Square.ToIndex()] = Impassable;
        }
    }
    const bool bHasBarrier = Field.bHasWalls || Field.bHasFlyingFortress;
    // Original bug: with walls also when nothing stands there.
    if(Field.bHasBuildingInMiddle || bHasBarrier)
    {
        Costs[Middle.ToIndex()] = Impassable;
    }
    if(!bHasBarrier)
    {
        return Costs;
    }
    if(Field.bHasWalls)
    {
        // The towers, also for those who fly
        for(const int Y : {0, Last})
        {
            for(const int X : {0, Last})
            {
                if(IsIntact(Field, X, Y))
                {
                    Costs[FBattleSquare{static_cast<int16_t>(BattleTownX + X), static_cast<int16_t>(BattleTownY + Y)}.ToIndex()] = Impassable;
                }
            }
        }
    }
    // Original bug: they also ignore a Flying Fortress.
    const bool bIgnoresWalls = Has(Mover.Values.MoveFlags, MV_FLYING | MV_TELEPORT | MV_MERGING) || Has(Mover.Values.Abilities, UA_NONCORPOREAL);
    if(!bIgnoresWalls)
    {
        BlockWalls(Costs, Field, FBattleField::IsInTown(Mover.Square));
    }
    return Costs;
}


std::array<bool, BattleSize> MovementRules::GetReachable(const FBattleState & State, size_t Unit, const IBattlePathfinder & Pathfinder)
{
    const FBattleUnit & Mover = State.Units[Unit];
    const int MovesLeft = (CanTeleport(Mover) && (Mover.MovesLeft > 0)) ? ReachOfTeleport : Mover.MovesLeft;
    std::array<bool, BattleSize> Reachable = Pathfinder.FindReachable(GetCosts(State, Unit), Mover.Square, MovesLeft);
    Reachable[Mover.Square.ToIndex()] = false;
    return Reachable;
}


FBattleMove MovementRules::Move(FBattleState & State, size_t Unit, FBattleSquare Target, const IBattlePathfinder & Pathfinder, const FBattleTables & Tables, IRandom & Random)
{
    FBattleUnit & Mover = State.Units[Unit];
    const FBattleSquare Start = Mover.Square;
    const auto Continue = [](FBattleSquare From, FBattleSquare To, FBattleSquare Point)
    {
        return FBattleSquare{static_cast<int16_t>(Point.X + To.X - From.X), static_cast<int16_t>(Point.Y + To.Y - From.Y)};
    };

    FBattleMove Result;
    if(CanTeleport(Mover))
    {
        Result.bTeleported = true;
        Result.Path.push_back(Target);
        Mover.Square = Target;
        Mover.Target = Continue(Start, Target, Mover.Target);
        Mover.MovesLeft = std::max(Mover.MovesLeft - MovesForTeleport, 0);
        return Result;
    }

    const std::vector<FBattlePathStep> Path = Pathfinder.FindPath(GetCosts(State, Unit), Start, Target);
    if(Path.empty())
    {
        return Result;
    }
    int Cost = 0;
    for(const FBattlePathStep & Step : Path)
    {
        Mover.Target = Step.Square;
        AddTo(Result.FireDamage, RollWallOfFire(State.Field, Mover, Tables, Random));
        Result.Path.push_back(Step.Square);
        Cost = Step.TotalCost;
        Mover.Square = Step.Square;         // also when it dies there
        if(Mover.State != EBattleUnitState::Active)
        {
            break;
        }
    }
    const FBattleSquare BeforeLast = (Path.size() > 1) ? Path[Path.size() - 2].Square : Start;
    Mover.Target = Continue(BeforeLast, Path.back().Square, Path.back().Square);        // looks where it was going
    Mover.MovesLeft = std::max(ToSignedByte(Mover.MovesLeft - Cost), 0);
    return Result;
}
