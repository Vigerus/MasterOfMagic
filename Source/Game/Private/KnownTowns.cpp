#include "KnownTowns.h"

#include <array>
#include <utility>

#include "MOM_DAT.h"
#include "MOX_DAT.h"

#include "Explore.h"
#include "Hotseat.h"
#include "MainScr_Maps.h"
#include "OldGameBridge.h"
#include "OldGameTowns.h"
#include "UNITTYPE.h"
#include "UnitMove.h"
#include "WZD_o059.h"

namespace
{

FMapPosition GetPosition(int wx, int wy, int wp)
{
    return FMapPosition{{wx, wy}, static_cast<EPlane>(wp)};
}


bool Is_In_Sight(const FMapPosition & Position)
{
    return Check_Square_Scouted(static_cast<int16_t>(Position.Square.X), static_cast<int16_t>(Position.Square.Y), static_cast<int16_t>(Position.Plane)) == ST_TRUE;
}


int16_t Find_City(const FMapPosition & Position)
{
    for(int16_t city_idx = 0; city_idx < _cities; city_idx++)
    {
        if(GetPosition(_CITIES[city_idx].wx, _CITIES[city_idx].wy, _CITIES[city_idx].wp) == Position)
        {
            return city_idx;
        }
    }
    return ST_UNDEFINED;
}


FSeenTown Look_At(int16_t city_idx)
{
    FSeenTown Seen;
    Seen.Town = OldGameBridge::GetTown(city_idx);
    Seen.Rebels = OldGameBridge::CountRebels(city_idx);
    Seen.MinimumFarmers = OldGameBridge::CountMinimumFarmers(city_idx);
    Seen.Turn = _turn;
    return Seen;
}


std::vector<EUnitType> Get_Garrison(int16_t city_idx)
{
    int16_t troop_count = 0;
    std::array<int16_t, MAX_STACK> troops = {};
    Player_Army_At_Square(_CITIES[city_idx].wx, _CITIES[city_idx].wy, _CITIES[city_idx].wp, _CITIES[city_idx].owner_idx, &troop_count, troops.data());
    std::vector<EUnitType> Garrison;
    for(size_t Index = 0; Index < static_cast<size_t>(troop_count); Index++)
    {
        if(Unit_Has_Invisibility(troops[Index]) != ST_TRUE)
        {
            Garrison.push_back(static_cast<EUnitType>(static_cast<uint8_t>(_UNITS[troops[Index]].type)));
        }
    }
    return Garrison;
}

} // namespace


void Remember_Towns_In_Sight()
{
    UTownMemory & Memory = Get_Town_Memory();
    std::vector<FMapPosition> Gone;
    for(const FSeenTown & Seen : Memory.GetTowns())
    {
        const int16_t city_idx = Find_City(Seen.Town.Position);
        if(Is_In_Sight(Seen.Town.Position) && ((city_idx == ST_UNDEFINED) || (_CITIES[city_idx].owner_idx == HUMAN_PLAYER_IDX)))
        {
            Gone.push_back(Seen.Town.Position);
        }
    }
    for(const FMapPosition & Position : Gone)
    {
        Memory.Forget(Position);
    }
    for(int16_t city_idx = 0; city_idx < _cities; city_idx++)
    {
        if((_CITIES[city_idx].owner_idx != HUMAN_PLAYER_IDX) && (Check_Square_Scouted(_CITIES[city_idx].wx, _CITIES[city_idx].wy, _CITIES[city_idx].wp) == ST_TRUE))
        {
            FSeenTown Seen = Look_At(city_idx);
            Seen.Garrison = Get_Garrison(city_idx);
            Memory.Remember(Seen);
        }
    }
}


void Remember_Explored_Towns()
{
    for(int16_t city_idx = 0; city_idx < _cities; city_idx++)
    {
        if((_CITIES[city_idx].owner_idx != HUMAN_PLAYER_IDX) && (Check_Square_Explored(_CITIES[city_idx].wx, _CITIES[city_idx].wy, _CITIES[city_idx].wp) == ST_TRUE))
        {
            Get_Town_Memory().Remember(Look_At(city_idx));
        }
    }
}


const FSeenTown * Find_Remembered_Town(int16_t wx, int16_t wy, int16_t wp)
{
    const FMapPosition Position = GetPosition(wx, wy, wp);
    return Is_In_Sight(Position) ? nullptr : Get_Town_Memory().FindAt(Position);
}


std::vector<FTownOnMap> Get_Towns_On_Map(int16_t wp)
{
    std::vector<FTownOnMap> Towns;
    for(int16_t city_idx = 0; city_idx < _cities; city_idx++)
    {
        const s_CITY & City = _CITIES[city_idx];
        if((City.wp == wp) && ((City.owner_idx == HUMAN_PLAYER_IDX) || (Check_Square_Scouted(City.wx, City.wy, wp) == ST_TRUE))
            && (Check_Square_Explored(City.wx, City.wy, wp) == ST_TRUE))
        {
            Towns.push_back({City.wx, City.wy, City.owner_idx, City.population, City.bldg_status[ToIndex(EBuilding::CityWalls)] == bs_Replaced, city_idx});
        }
    }
    for(const FSeenTown & Seen : Get_Town_Memory().GetTowns())
    {
        const FMapPosition & Position = Seen.Town.Position;
        if((static_cast<int>(Position.Plane) == wp) && !Is_In_Sight(Position))
        {
            const int16_t city_idx = Find_City(Position);
            if((city_idx != ST_UNDEFINED) && (_CITIES[city_idx].owner_idx == HUMAN_PLAYER_IDX))
            {
                continue;
            }
            Towns.push_back({static_cast<int16_t>(Position.Square.X), static_cast<int16_t>(Position.Square.Y), static_cast<int16_t>(OldGameBridge::ToPlayerIndex(Seen.Town.Owner)),
                static_cast<int16_t>(Seen.Town.Population), Seen.Town.Buildings[static_cast<size_t>(ToIndex(EBuilding::CityWalls))] == EBuildingState::Replaced, city_idx});
        }
    }
    return Towns;
}
