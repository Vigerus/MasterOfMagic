#include "OldGameBridge.h"
#include "OldGameBridgeHelpers.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <string>
#include <vector>

#include "LBX_Load.h"
#include "MOM_DAT.h"
#include "MOX_DAT.h"
#include "MOX_DEF.h"
#include "Util.h"

#include "CITYCALC.h"
#include "RACETYPE.h"
#include "Terrain.h"
#include "UNITTYPE.h"

static_assert(sizeof(s_CITY) == 114);
static_assert(sizeof(s_CITY_QUEUE) == 28);
static_assert(sizeof(s_FORTRESS) == 4);
static_assert(ToIndex(ECityEnchantment::Nightshade) == NUM_CITY_ENCHANTMENTS - 1);

namespace
{

using namespace OldGameBridge;

constexpr int MineralBits = 0x0F;       // of the terrain special

FCityId ToTownId(int Slot)
{
    return FCityId(static_cast<uint32_t>(Slot + 1));
}

FProduct ToProduct(int Old)
{
    if(Old >= ToIndex(EBuilding::FirstUnit))
    {
        return FProduct::Make(static_cast<EUnitType>(Old - ToIndex(EBuilding::FirstUnit)));
    }
    switch(static_cast<EBuilding>(Old))
    {
        case EBuilding::TradeGoods: return FProduct{FProduct::EKind::TradeGoods};
        case EBuilding::Housing: return FProduct{FProduct::EKind::Housing};
        case EBuilding::Repeat: return FProduct{FProduct::EKind::Repeat};
        case EBuilding::Auto: return FProduct{FProduct::EKind::Undecided};
        default: return FProduct::Make(static_cast<EBuilding>(Old));
    }
}

int16_t ToOldProduct(const FProduct & Product)
{
    switch(Product.Kind)
    {
        case FProduct::EKind::TradeGoods: return static_cast<int16_t>(ToIndex(EBuilding::TradeGoods));
        case FProduct::EKind::Housing: return static_cast<int16_t>(ToIndex(EBuilding::Housing));
        case FProduct::EKind::Repeat: return static_cast<int16_t>(ToIndex(EBuilding::Repeat));
        case FProduct::EKind::Undecided: return static_cast<int16_t>(ToIndex(EBuilding::Auto));
        case FProduct::EKind::Unit: return static_cast<int16_t>(ToIndex(EBuilding::FirstUnit) + ToIndex(Product.Unit));
        default: return static_cast<int16_t>(ToIndex(Product.Building));
    }
}

EBuildingState ToState(int Old)
{
    switch(Old)
    {
        case bs_NotBuilt: return EBuildingState::NotBuilt;
        case bs_Replaced: return EBuildingState::Replaced;
        case bs_Built: return EBuildingState::Built;
        default: return EBuildingState::Removed;
    }
}

int8_t ToOldState(EBuildingState State)
{
    return static_cast<int8_t>(static_cast<int>(State) + bs_NotBuilt);
}
static_assert(static_cast<int>(EBuildingState::Removed) + bs_NotBuilt == bs_Removed);

ETownTerrain ToTerrain(int Old)
{
    switch(Old)
    {
        case btp_BREQ_Forest: return ETownTerrain::Forest;
        case btp_BREQ_Grass: return ETownTerrain::Grass;
        case btp_BREQ_Water: return ETownTerrain::Water;
        case btp_BREQ_Hill: return ETownTerrain::Hill;
        default: return ETownTerrain::None;
    }
}

FTown ReadTown(int Slot)
{
    const s_CITY & Old = _CITIES[Slot];
    FTown Town;
    Town.Id = ToTownId(Slot);
    Town.Name = std::string(Old.name, strnlen(Old.name, LEN_CITY_NAME));
    Town.Race = static_cast<ERace>(static_cast<int>(Old.race));
    Town.Position = MakePosition(Old.wx, Old.wy, Old.wp);
    Town.Owner = ToWizardId(Old.owner_idx);
    Town.Population = Old.population;
    Town.Growth = Old.Pop_10s;
    Town.Size = Old.size;
    Town.Farmers = Old.farmer_count;
    std::transform(std::begin(Old.bldg_status), std::end(Old.bldg_status), Town.Buildings.begin(), ToState);
    Town.BuildingCount = Old.bldg_cnt;
    Town.bHasSoldBuilding = (Old.sold_building != ST_FALSE);
    for(size_t Index = 0; Index < static_cast<size_t>(ToIndex(ECityEnchantment::Nightshade)); Index++)
    {
        Town.Enchantments[Index] = (Old.enchantments[Index] > 0) ? ToWizardId(Old.enchantments[Index] - 1) : FWizardId();
    }
    Town.NightshadeCount = Old.enchantments[ToIndex(ECityEnchantment::Nightshade)];
    Town.Product = ToProduct(Old.construction);
    Town.Production = Old.Prod_Accu;
    std::transform(_city_queues[Slot].products, _city_queues[Slot].products + _city_queues[Slot].count, std::back_inserter(Town.Queue), ToProduct);
    Town.Output = FTownOutput{Old.food_units, Old.production_units, Old.gold_units, Old.building_maintenance, Old.research_units, Old.mana_units};
    for(int Player = 0; Player < _num_players; Player++)
    {
        uint8_t Contacts = Old.contacts;
        if(Test_Bit_Field(static_cast<int16_t>(Player), &Contacts) != ST_FALSE)
        {
            Town.KnownBy.push_back(ToWizardId(Player));
        }
    }
    return Town;
}

void WriteTown(const FTown & Town, int Slot)
{
    s_CITY & Old = _CITIES[Slot];
    char Name[LEN_CITY_NAME] = {};
    std::copy_n(Town.Name.begin(), std::min(Town.Name.size(), std::size(Name) - 1), std::begin(Name));
    Old.name.SetBytes(Name);
    Old.race = static_cast<int8_t>(ToIndex(Town.Race));
    Old.wx = static_cast<int8_t>(Town.Position.Square.X);
    Old.wy = static_cast<int8_t>(Town.Position.Square.Y);
    Old.wp = static_cast<int8_t>(Town.Position.Plane);
    Old.owner_idx = static_cast<int8_t>(ToPlayerIndex(Town.Owner));
    Old.population = static_cast<int8_t>(Town.Population);
    Old.Pop_10s = static_cast<int16_t>(Town.Growth);
    Old.size = static_cast<int8_t>(Town.Size);
    Old.farmer_count = static_cast<int8_t>(Town.Farmers);
    std::transform(Town.Buildings.begin(), Town.Buildings.end(), std::begin(Old.bldg_status), ToOldState);
    Old.bldg_cnt = static_cast<int8_t>(Town.BuildingCount);
    Old.sold_building = Town.bHasSoldBuilding ? ST_TRUE : ST_FALSE;
    for(size_t Index = 0; Index < static_cast<size_t>(ToIndex(ECityEnchantment::Nightshade)); Index++)
    {
        Old.enchantments[Index] = static_cast<int8_t>(Town.Enchantments[Index].GetValue());      // player index + 1, as the ID
    }
    Old.enchantments[ToIndex(ECityEnchantment::Nightshade)] = static_cast<int8_t>(Town.NightshadeCount);
    Old.construction = ToOldProduct(Town.Product);
    Old.Prod_Accu = static_cast<int16_t>(Town.Production);
    _city_queues[Slot].count = static_cast<int16_t>(std::min<size_t>(Town.Queue.size(), CITY_QUEUE_SIZE));
    std::transform(Town.Queue.begin(), Town.Queue.begin() + _city_queues[Slot].count, _city_queues[Slot].products, ToOldProduct);
    Old.food_units = static_cast<uint8_t>(Town.Output.Food);
    Old.production_units = static_cast<uint8_t>(Town.Output.Production);
    Old.gold_units = static_cast<uint8_t>(Town.Output.Gold);
    Old.building_maintenance = static_cast<uint8_t>(Town.Output.Upkeep);
    Old.research_units = static_cast<uint8_t>(Town.Output.Research);
    Old.mana_units = static_cast<uint8_t>(Town.Output.Power);
    uint8_t Contacts = 0;
    for(const FWizardId Wizard : Town.KnownBy)
    {
        Set_Bit_Field(ToShortIndex(Wizard), &Contacts);
    }
    Old.contacts = Contacts;
}


// The land in the globals
class FOldTownMap final : public ITownMap
{
public:
    FTownSquare GetSquare(FMapPosition Position) const override
    {
        const int16_t X = Position.Square.X;
        const int16_t Y = Position.Square.Y;
        const int16_t Plane = static_cast<int16_t>(Position.Plane);
        const size_t Index = (static_cast<size_t>(Plane) * WORLD_SIZE) + Position.Square.ToIndex();
        const int Special = _map_square_terrain_specials[Index];

        const bool bIsShared = (City_Area_Square_Is_Shared(X, Y, Plane) != ST_FALSE);

        FTownSquare Square;
        Square.FoodHalves = Square_Food_x2(X, Y, Plane) * (bIsShared ? 2 : 1);      // the old function has halved an even number
        Square.ProductionPercent = GetUnsharedPercent(Square_Production_Bonus(X, Y, Plane, ST_FALSE), bIsShared);
        Square.Mineral = Special & MineralBits;
        Square.bHasWildGame = (Special & TS_WILDGAME) != 0;
        Square.bHasNightshade = (Special & TS_NIGHTSHADE) != 0;
        Square.bIsCorrupted = (_map_square_flags[Index] & MSF_CORRUPTION) != 0;
        Square.Terrain = ToTerrain(Building_Terrain_Type_Prerequisite(X, Y, Plane));
        Square.bIsForest = (Square.Terrain == ETownTerrain::Forest);
        return Square;
    }

    int GetTradePercent(FMapPosition Position) const override
    {
        return Square_Gold_Bonus(Position.Square.X, Position.Square.Y, static_cast<int16_t>(Position.Plane));
    }

    bool AreConnectedByRoad(FMapPosition First, FMapPosition Second) const override
    {
        const int From = FindTownSlot(First);
        const int To = FindTownSlot(Second);
        return (From >= 0) && (To >= 0)
            && (Test_Bit_Field(static_cast<int16_t>(To), reinterpret_cast<uint8_t *>(&_CITIES[From].road_connections[0])) != ST_FALSE);
    }

private:
    // The old function halves it for a square that two towns share: 3 and 5 become 1 and 2.
    static int GetUnsharedPercent(int Percent, bool bIsShared)
    {
        return (bIsShared && (Percent > 0)) ? ((Percent * 2) + 1) : Percent;
    }

    static int FindTownSlot(FMapPosition Position)
    {
        for(int Slot = 0; Slot < _cities; Slot++)
        {
            if(MakePosition(_CITIES[Slot].wx, _CITIES[Slot].wy, _CITIES[Slot].wp) == Position)
            {
                return Slot;
            }
        }
        return -1;
    }
};

} // namespace


FTownTables OldGameBridge::MakeTownTables()
{
    constexpr int FirstTerrain = btp_BREQ_Forest;       // smaller ones are buildings

    // The program needs the tables before the old code loads its own copies.
    std::vector<s_BLDG_DATA> OldBuildings(NUM_BUILDINGS);
    static char BuildingsFile[] = "BUILDDAT";
    LBX_Load_Data_Static(BuildingsFile, 0, reinterpret_cast<SAMB_ptr>(OldBuildings.data()), 0, NUM_BUILDINGS, sizeof(s_BLDG_DATA));

    std::array<int8_t, NUM_RACES * NUM_RACES> OldUnrest = {};
    static char UnrestFile[] = "TERRSTAT";
    LBX_Load_Data_Static(UnrestFile, 1, reinterpret_cast<SAMB_ptr>(OldUnrest.data()), 0, 1, static_cast<uint16_t>(OldUnrest.size()));

    FTownTables Tables;
    for(const s_BLDG_DATA & Old : OldBuildings)
    {
        FBuildingInfo Info;
        Info.Name = Old.name;
        Info.Cost = Old.construction_cost;
        Info.Upkeep = std::abs(Old.maintenance_cost);
        if(Old.reqd_bldg_1 >= FirstTerrain)
        {
            Info.NeedsTerrain = ToTerrain(Old.reqd_terrain);
        }
        else
        {
            Info.Needs[0] = static_cast<EBuilding>(Old.reqd_bldg_1);
        }
        Info.Needs[1] = static_cast<EBuilding>(Old.reqd_bldg_2);
        if(Old.replace_bldg != ST_UNDEFINED)
        {
            Info.Replaces = static_cast<EBuilding>(Old.replace_bldg);
        }
        Tables.Buildings.push_back(Info);
    }
    for(int Index = 0; Index < NUM_RACES; Index++)
    {
        const s_RACE_TYPE & Old = _race_type_table[Index];
        FRaceInfo Info;
        std::transform(Old.cant_build, Old.cant_build + Old.cant_build_count, std::back_inserter(Info.CannotBuild),
            [](int16_t Building) { return static_cast<EBuilding>(Building); });
        Info.PopulationGrowth = Old.Growth_Mod;
        Info.OutpostGrowth = Old.outpost_growth_rate;
        const auto Unrest = OldUnrest.begin() + (Index * NUM_RACES);
        Info.Unrest.assign(Unrest, Unrest + NUM_RACES);
        Tables.Races.push_back(Info);
    }
    Tables.TaxUnrest.assign(std::begin(tax_unrest_pct_table), std::end(tax_unrest_pct_table));
    return Tables;
}


std::vector<FTown> OldGameBridge::ReadTowns()
{
    std::vector<FTown> Towns;
    for(int Slot = 0; Slot < _cities; Slot++)
    {
        Towns.push_back(ReadTown(Slot));
    }
    return Towns;
}


void OldGameBridge::WriteTowns(const std::vector<FTown> & Towns)
{
    assert(Towns.size() <= MAX_CITY_COUNT);
    _cities_writable = static_cast<int16_t>(Towns.size());
    for(size_t Slot = 0; Slot < Towns.size(); Slot++)
    {
        WriteTown(Towns[Slot], static_cast<int>(Slot));
    }
}


void OldGameBridge::AddTownSlot()
{
    assert(_cities < NUM_CITIES);
    _cities_writable++;
}


void OldGameBridge::RemoveTownSlot(int Slot)
{
    assert((Slot >= 0) && (Slot < _cities));
    const size_t Behind = static_cast<size_t>(_cities - 1 - Slot);
    std::memmove(static_cast<void *>(_CITIES + Slot), _CITIES + Slot + 1, Behind * sizeof(s_CITY));
    std::memmove(static_cast<void *>(_city_queues + Slot), _city_queues + Slot + 1, Behind * sizeof(s_CITY_QUEUE));
    _cities_writable--;
}


std::vector<FCapital> OldGameBridge::ReadCapitals()
{
    std::vector<FCapital> Capitals;
    for(int Player = 0; Player < _num_players; Player++)
    {
        const s_FORTRESS & Old = _FORTRESSES[Player];
        Capitals.push_back({ToWizardId(Player), MakePosition(Old.wx, Old.wy, Old.wp), static_cast<ERace>(_players[Player].capital_race),
            Old.active == ST_TRUE});
    }
    return Capitals;
}


const ITownMap & OldGameBridge::GetTownMap()
{
    static const FOldTownMap Map;       // has no data
    return Map;
}


FTownInput OldGameBridge::ReadTownInput(const FOverlandEnchantmentSet & Enchantments)
{
    constexpr int Active = 2;
    FTownInput Input{GetTownMap(), Enchantments};
    Input.bIsManaShort = (events_table->Mana_Short_Status == Active);
    Input.bIsGoodMoon = (events_table->Good_Moon_Status == Active);
    Input.bIsBadMoon = (events_table->Bad_Moon_Status == Active);
    if(events_table->Population_Boom_Status != 0)
    {
        Input.GrowingTown = ToTownId(events_table->Population_Boom_Data);
    }
    return Input;
}


FTownBonus OldGameBridge::ReadTownBonus(FWizardId Wizard)
{
    if(!Wizard.IsValid() || (ToPlayerIndex(Wizard) == HUMAN_PLAYER_IDX))
    {
        return {};
    }
    const s_DIFFICULTY_MODIFIERS & Old = difficulty_modifiers_table[_difficulty];
    return FTownBonus{Old.population_growth, Old.food, Old.production, Old.gold, Old.maintenance, Old.research, Old.mana};
}


// Nobody listens yet. Towns will, when it is connected.
void OnOldTownChanged(const void *)
{
}
