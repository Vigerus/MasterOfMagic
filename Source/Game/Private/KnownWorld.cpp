#include "KnownWorld.h"

#include <algorithm>
#include <array>
#include <functional>
#include <utility>

#include "MOM_DAT.h"
#include "MOX_DAT.h"

#include "Explore.h"
#include "Hotseat.h"
#include "FLIC_Draw.h"
#include "MainScr.h"
#include "VideoPages.h"
#include "MainScr_Maps.h"
#include "OldGameBridgeHelpers.h"
#include "UnitMemory.h"
#include "OldGameBridge.h"
#include "OldGameTowns.h"
#include "UNITTYPE.h"
#include "UnitMove.h"
#include "WZD_o059.h"

namespace
{

// So long units stay on the map after the turn in which they were seen. In the last one they are faint.
constexpr int UnitEchoTurns = 2;


// Every second pixel is as it was before.
void Draw_Faint(int16_t x, int16_t y, const std::function<void()> & Draw_Picture)
{
    std::array<uint8_t, static_cast<size_t>(SQUARE_WIDTH * SQUARE_HEIGHT)> Before = {};
    const auto Get_Line = [&](int row) { return current_video_page + ((y + row) * SCREEN_WIDTH) + x; };
    for(int row = 0; row < SQUARE_HEIGHT; row++)
    {
        std::copy_n(Get_Line(row), SQUARE_WIDTH, &Before[static_cast<size_t>(row * SQUARE_WIDTH)]);
    }
    Draw_Picture();
    for(int row = 0; row < SQUARE_HEIGHT; row++)
    {
        for(int column = (row % 2); column < SQUARE_WIDTH; column += 2)
        {
            Get_Line(row)[column] = Before[static_cast<size_t>((row * SQUARE_WIDTH) + column)];
        }
    }
}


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


void Remember_Units_In_Sight()
{
    UUnitMemory & Memory = Get_Unit_Memory();
    Memory.ForgetBefore(_turn - UnitEchoTurns);
    std::vector<FMapPosition> Visible;
    for(const FSeenUnit & Seen : Memory.GetUnits())
    {
        if(Is_In_Sight(Seen.Position))
        {
            Visible.push_back(Seen.Position);
        }
    }
    for(const FMapPosition & Position : Visible)
    {
        Memory.ForgetAt(Position);
    }

    std::vector<int16_t> Units;
    for(int16_t unit_idx = 0; unit_idx < _units; unit_idx++)
    {
        const s_UNIT & Unit = _UNITS[unit_idx];
        // Those in a town are its garrison.
        if((Unit.owner_idx != ST_UNDEFINED) && (Unit.owner_idx != HUMAN_PLAYER_IDX) && (Unit.wp >= 0) && (Unit.wp < NUM_PLANES)
            && (Check_Square_Scouted(Unit.wx, Unit.wy, Unit.wp) == ST_TRUE) && (Unit_Has_Invisibility(unit_idx) != ST_TRUE)
            && (Find_City(GetPosition(Unit.wx, Unit.wy, Unit.wp)) == ST_UNDEFINED))
        {
            Units.push_back(unit_idx);
        }
    }
    std::ranges::stable_sort(Units, std::greater(), [](int16_t unit_idx) { return static_cast<int>(_UNITS[unit_idx].Draw_Priority); });
    for(const int16_t unit_idx : Units)
    {
        const s_UNIT & Unit = _UNITS[unit_idx];
        Memory.Remember({OldGameBridge::ToUnitId(unit_idx), static_cast<EUnitType>(static_cast<uint8_t>(Unit.type)), OldGameBridge::ToWizardId(Unit.owner_idx),
            GetPosition(Unit.wx, Unit.wy, Unit.wp), _turn});
    }
}

} // namespace


void Remember_What_Is_In_Sight()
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
    Remember_Units_In_Sight();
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
            Towns.push_back({City.wx, City.wy, City.owner_idx, City.population, City.size, City.name.AsOldText(), City.bldg_status[ToIndex(EBuilding::CityWalls)] == bs_Replaced, city_idx});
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
                static_cast<int16_t>(Seen.Town.Population), static_cast<int16_t>(Seen.Town.Size), Seen.Town.Name, Seen.Town.Buildings[static_cast<size_t>(ToIndex(EBuilding::CityWalls))] == EBuildingState::Replaced, city_idx});
        }
    }
    return Towns;
}


std::vector<FSeenUnit> Get_Remembered_Units(int16_t wx, int16_t wy, int16_t wp)
{
    std::vector<FSeenUnit> Units;
    if(!Was_Square_Seen_This_Turn(wx, wy, wp))
    {
        std::ranges::copy_if(Get_Unit_Memory().GetUnits(), std::back_inserter(Units), [&](const FSeenUnit & Seen) { return Seen.Position == GetPosition(wx, wy, wp); });
    }
    return Units;
}


void Draw_Seen_Units(int16_t screen_x, int16_t screen_y, int16_t map_grid_width, int16_t map_grid_height, int16_t world_grid_x, int16_t world_grid_y, int16_t wp)
{
    std::vector<FMapPosition> Drawn;
    for(const FSeenUnit & Seen : Get_Unit_Memory().GetUnits())
    {
        const int wx = Seen.Position.Square.X;
        const int wy = Seen.Position.Square.Y;
        const int column = (wx - world_grid_x + WORLD_WIDTH) % WORLD_WIDTH;
        const int row = wy - world_grid_y;
        if((static_cast<int>(Seen.Position.Plane) != wp) || (column >= map_grid_width) || (row < 0) || (row >= map_grid_height)
            || (std::ranges::find(Drawn, Seen.Position) != Drawn.end())
            || Was_Square_Seen_This_Turn(static_cast<int16_t>(wx), static_cast<int16_t>(wy), wp))      // what is there now is drawn already
        {
            continue;
        }
        Drawn.push_back(Seen.Position);
        const int16_t owner_idx = static_cast<int16_t>(OldGameBridge::ToPlayerIndex(Seen.Owner));
        const int16_t x = static_cast<int16_t>(screen_x + (column * SQUARE_WIDTH));
        const int16_t y = static_cast<int16_t>(screen_y + (row * SQUARE_HEIGHT));
        const auto Draw_Unit = [&]
        {
            Draw(x, y, _unit_colored_backgrounds_seg[(owner_idx == NEUTRAL_PLAYER_IDX) ? BNR_Brown : _players[owner_idx].banner_id]);
            Draw_Unit_Type_Figure(x, y, Seen.Type, owner_idx);
        };
        if((_turn - Seen.Turn) >= UnitEchoTurns)
        {
            Draw_Faint(x, y, Draw_Unit);
        }
        else
        {
            Draw_Unit();
        }
    }
}
