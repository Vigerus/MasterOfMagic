#include "Towns/TownsOldWorld.h"

#include <algorithm>
#include <array>
#include <cstring>
#include <sstream>
#include <variant>

#include "MOX_DAT.h"
#include "MOX_DEF.h"
#include "random.h"

#include "CITYCALC.h"
#include "CityQueue.h"
#include "OldGameUnits.h"
#include "ProdScr.h"
#include "Terrain.h"
#include "UNITTYPE.h"
#include "WZD_o143.h"

namespace TownFakes
{

namespace
{

constexpr int EventIsActive = 2;

int CountUnitsAt(int X, int Y)
{
    return static_cast<int>(std::count_if(_UNITS, _UNITS + _units, [X, Y](const s_UNIT & Unit) { return (Unit.wx == X) && (Unit.wy == Y); }));
}


bool IsTownAt(int X, int Y, int Plane)
{
    return std::any_of(_CITIES, _CITIES + _cities, [=](const s_CITY & City) { return (City.wx == X) && (City.wy == Y) && (City.wp == Plane); });
}


bool CanBeReplaced(int Building)
{
    return std::any_of(bldg_data_table, bldg_data_table + NUM_BUILDINGS, [Building](const s_BLDG_DATA & Data) { return Data.replace_bldg == Building; });
}

} // namespace


FOldState::FOldState() : Seed(Get_Random_Seed())
{
    const auto Copy = [this](void * Data, size_t Size)
    {
        const char * Bytes = static_cast<const char *>(Data);
        Copies.push_back({Data, std::vector<char>(Bytes, Bytes + Size)});
    };
    Copy(_UNITS, NUM_UNITS * sizeof(s_UNIT));
    Copy(_players, NUM_PLAYERS * sizeof(s_WIZARD));
    for(int Player = 0; Player < _num_players; Player++)
    {
        Copy(_HEROES2_writable[Player], sizeof(*_HEROES2_writable[Player]));
    }
    Copy(_CITIES, MAX_CITY_COUNT * sizeof(s_CITY));
    Copy(_city_queues, sizeof(_city_queues));
    Copy(_FORTRESSES, NUM_FORTRESSES * sizeof(s_FORTRESS));
    Copy(_map_square_flags, NUM_PLANES * WORLD_SIZE);
    Copy(_map_square_terrain_specials, NUM_PLANES * WORLD_SIZE);
    Copy(movement_mode_cost_maps, NUM_PLANES * sizeof(s_MOVE_MODE_COST_MAPS));
    Copy(events_table, sizeof(*events_table));
    Copy(&_units_writable, sizeof(_units_writable));
    Copy(&_cities, sizeof(_cities));
    Copy(&_difficulty, sizeof(_difficulty));
    Copy(&grand_vizier, sizeof(grand_vizier));
}


void FOldState::Restore() const
{
    for(const FCopy & Copy : Copies)
    {
        std::memcpy(Copy.Data, Copy.Bytes.data(), Copy.Bytes.size());
    }
    Set_Random_Seed(Seed);
    Reset_City_Area_Bitfields();
    OldGameBridge::TakeOverGame();
}


FTownSquare FLandWithAllFood::GetSquare(FMapPosition Position) const
{
    FTownSquare Square = OldGameBridge::GetTownMap().GetSquare(Position);
    if(City_Area_Square_Is_Shared(Position.Square.X, Position.Square.Y, static_cast<int16_t>(Position.Plane)) != ST_FALSE)
    {
        Square.FoodHalves *= 2;
    }
    return Square;
}


FCityId ToTownId(int Slot)
{
    return FCityId(static_cast<uint32_t>(Slot + 1));
}


const FTownTables & GetTownTables()
{
    static const FTownTables Tables = OldGameBridge::MakeTownTables();
    return Tables;
}


const FUnitTypeTable & GetUnitTypes()
{
    static const FUnitTypeTable UnitTypes = OldGameBridge::MakeUnitTypeTable();
    return UnitTypes;
}


std::vector<FCapital> ReadAllCapitals()
{
    std::vector<FCapital> Capitals;
    for(int Player = 0; Player < _num_players; Player++)
    {
        const s_FORTRESS & Old = _FORTRESSES[Player];
        const FMapPosition Position{{Old.wx, Old.wy}, static_cast<EPlane>(Old.wp)};
        Capitals.push_back({OldGameBridge::ToWizardId(Player), Position, static_cast<ERace>(_players[Player].capital_race)});
    }
    return Capitals;
}


FNewTowns::FNewTowns()
    : Input([this]
    {
        const FTownInput Old = OldGameBridge::ReadTownInput(Enchantments);
        return FTownInput{Land, Enchantments, Old.bIsManaShort, Old.bIsGoodMoon, Old.bIsBadMoon, Old.GrowingTown};
    }())
    , Listener(Events.Add([this](const FGameEvent & Event)
    {
        if(const FTownReport * Report = std::get_if<FTownReport>(&Event))
        {
            Reports.push_back(*Report);
        }
    }))
    , Units(CreateUnits(GetUnitTypes(), *Wizards, Heroes, Items, *Generator, Ids, Events, OldGameBridge::ReadUnits()))
    , Towns(CreateTowns(GetTownTables(), GetUnitTypes(), Settings, *Wizards, *Units, *Generator, Ids, Events))
{
    Towns->TakeOver(OldGameBridge::ReadTowns(), ReadAllCapitals());
    for(int Player = 0; Player < _num_players; Player++)
    {
        const FWizardId Wizard = OldGameBridge::ToWizardId(Player);
        Towns->SetBonus(Wizard, OldGameBridge::ReadTownBonus(Wizard));
        Towns->SetChoosesProducts(Wizard, (Player != HUMAN_PLAYER_IDX) || (grand_vizier == ST_TRUE));
    }
    for(int Player = 1; Player <= NEUTRAL_PLAYER_IDX; Player++)
    {
        Units->SetUpkeepPercent(OldGameBridge::ToWizardId(Player), (_difficulty == god_Impossible) ? 50 : ((_difficulty == god_Hard) ? 75 : 100));
    }
}


std::vector<FTown> FNewTowns::GetAll() const
{
    std::vector<FTown> Result;
    for(const FCityId Id : Towns->GetAll())
    {
        Result.push_back(*Towns->Find(Id));
    }
    return Result;
}


int FNewTowns::CountReports(FTownReport::EKind Kind, FWizardId Owner) const
{
    return static_cast<int>(std::count_if(Reports.begin(), Reports.end(),
        [=](const FTownReport & Report) { return (Report.Kind == Kind) && (Report.Owner == Owner); }));
}


std::vector<FTown> ToComparable(std::vector<FTown> Towns)
{
    for(FTown & Town : Towns)
    {
        Town.Id = FCityId();
        if((Town.Queue.size() == 1) || (!Town.Queue.empty() && (Town.Queue.front() != Town.Product)))
        {
            Town.Queue.clear();
        }
    }
    return Towns;
}


namespace
{

std::string Describe(const FTown & Town)
{
    const FTownOutput & Output = Town.Output;
    std::ostringstream Text;
    Text << Town.Name << " race " << ToIndex(Town.Race) << " owner " << Town.Owner.GetValue() << " population " << Town.Population << " growth "
        << Town.Growth << " size " << Town.Size << " farmers " << Town.Farmers << " sold " << Town.bHasSoldBuilding << " product "
        << static_cast<int>(Town.Product.Kind) << "/" << ToIndex(Town.Product.Building) << "/" << ToIndex(Town.Product.Unit) << " production "
        << Town.Production << " queue " << Town.Queue.size() << " output " << Output.Food << "," << Output.Production << "," << Output.Gold << ","
        << Output.Upkeep << "," << Output.Research << "," << Output.Power << " buildings " << Town.BuildingCount << ":";
    for(const EBuildingState State : Town.Buildings)
    {
        Text << static_cast<int>(State);
    }
    Text << " enchantments ";
    for(const FWizardId Wizard : Town.Enchantments)
    {
        Text << Wizard.GetValue();
    }
    Text << " nightshade " << Town.NightshadeCount << " known by " << Town.KnownBy.size();
    return Text.str();
}

} // namespace


void ExpectSameTowns(const std::vector<FTown> & New, const std::vector<FTown> & Old)
{
    ASSERT_EQ(New.size(), Old.size());
    for(size_t Index = 0; Index < New.size(); Index++)
    {
        const FTown & Left = New[Index];
        const FTown & Right = Old[Index];
        ASSERT_EQ(Left, Right) << "town " << Index << " of " << New.size() << "\nnew " << Describe(Left) << "\nold " << Describe(Right);
    }
}


void FOldWorldTest::ChangeWizards()
{
    for(int Player = 0; Player < _num_players; Player++)
    {
        s_WIZARD & Wizard = _players[Player];
        Wizard.tax_rate = static_cast<uint16_t>(Pick(7));
        Wizard.capital_race = static_cast<uint8_t>(Pick(NUM_RACES));
        Wizard.divine_power = Maybe(25) ? 1 : 0;
        Wizard.infernal_power = Maybe(25) ? 1 : 0;
        Wizard.alchemy = Maybe(30) ? 1 : 0;
        Wizard.warlord = Maybe(30) ? 1 : 0;
        Wizard.gold_reserve = static_cast<int16_t>(Pick(2000));
        Wizard.spellranks[sbr_Life] = static_cast<int16_t>(Maybe(50) ? Pick(11) : 0);
        Wizard.spellranks[sbr_Death] = static_cast<int16_t>(Maybe(50) ? Pick(11) : 0);
        for(const EOverlandEnchantment Enchantment : {EOverlandEnchantment::GreatWasting, EOverlandEnchantment::Armageddon, EOverlandEnchantment::JustCause,
            EOverlandEnchantment::Awareness, EOverlandEnchantment::ChaosSurge, EOverlandEnchantment::Crusade})
        {
            Wizard.Globals[ToIndex(Enchantment)] = static_cast<int8_t>(Maybe(12) ? (Player + 1) : 0);
        }
    }
    _difficulty = static_cast<int16_t>(Pick(NUM_DIFFICULTY_LEVEL));
    grand_vizier = Maybe(25) ? ST_TRUE : ST_FALSE;
}


void FOldWorldTest::ChangeEvents()
{
    events_table->Mana_Short_Status = Maybe(10) ? EventIsActive : 0;
    events_table->Good_Moon_Status = Maybe(30) ? EventIsActive : 0;
    events_table->Bad_Moon_Status = Maybe(30) ? EventIsActive : 0;
    events_table->Population_Boom_Status = Maybe(70) ? 1 : 0;
    events_table->Population_Boom_Data = static_cast<int16_t>(Pick(_cities));
}


void FOldWorldTest::ChangeLand()
{
    for(int Index = 0; Index < NUM_PLANES * WORLD_SIZE; Index++)
    {
        const int Mineral = Maybe(40) ? Pick(TS_CRYSX + 1) : TS_NONE;
        const int Plant = Maybe(20) ? TS_WILDGAME : (Maybe(10) ? TS_NIGHTSHADE : TS_NONE);
        _map_square_terrain_specials[Index] = static_cast<uint8_t>(Mineral | Plant);
        _map_square_flags[Index] = static_cast<uint8_t>((_map_square_flags[Index] & ~MSF_CORRUPTION) | (Maybe(8) ? MSF_CORRUPTION : 0));
    }
}


// Towns next to each other and at the edges of the map. The fortress goes with its town.
void FOldWorldTest::MoveTowns()
{
    for(int Slot = 0; Slot < _cities; Slot++)
    {
        s_CITY & City = _CITIES[Slot];
        const s_CITY & Other = _CITIES[Pick(_cities)];
        int X = City.wx;
        int Y = City.wy;
        if(Maybe(30))
        {
            X = (Other.wx + Pick(7) - 3 + WORLD_WIDTH) % WORLD_WIDTH;
            Y = std::clamp(Other.wy + Pick(7) - 3, 0, WORLD_HEIGHT - 1);
        }
        else if(Maybe(20))
        {
            X = (Pick(5) - 2 + WORLD_WIDTH) % WORLD_WIDTH;
        }
        else if(Maybe(20))
        {
            Y = Maybe(50) ? Pick(3) : (WORLD_HEIGHT - 1 - Pick(3));
        }
        if(IsTownAt(X, Y, City.wp))
        {
            continue;
        }
        for(int Player = 0; Player < NUM_FORTRESSES; Player++)
        {
            s_FORTRESS & Fortress = _FORTRESSES[Player];
            if((Fortress.wx == City.wx) && (Fortress.wy == City.wy) && (Fortress.wp == City.wp))
            {
                Fortress.wx = static_cast<int8_t>(X);
                Fortress.wy = static_cast<int8_t>(Y);
            }
        }
        City.wx = static_cast<int8_t>(X);
        City.wy = static_cast<int8_t>(Y);
    }
    Reset_City_Area_Bitfields();
}


int FOldWorldTest::PickProduct(int Slot)
{
    for(int Attempt = 0; Attempt < 200; Attempt++)
    {
        const int Product = Maybe(40) ? (ToIndex(EBuilding::Barracks) + Pick(NUM_BUILDINGS - ToIndex(EBuilding::Barracks)))
            : (ToIndex(EBuilding::FirstUnit) + ToIndex(EUnitType::Trireme) + Pick(ToIndex(EUnitType::MagicSpirit) - ToIndex(EUnitType::Trireme)));
        const bool bIsForAnyone = (_CITIES[Slot].owner_idx != HUMAN_PLAYER_IDX) && Maybe(10);
        if(bIsForAnyone || (City_Can_Produce(static_cast<int16_t>(Slot), static_cast<int16_t>(Product), &_city_queues[Slot], _city_queues[Slot].count) != ST_FALSE))
        {
            return Product;
        }
    }
    return ToIndex(EBuilding::Housing);
}


void FOldWorldTest::FillQueue(int Slot)
{
    s_CITY_QUEUE & Queue = _city_queues[Slot];
    Queue.count = 1;
    Queue.products[0] = static_cast<int16_t>(ToIndex(Maybe(50) ? EBuilding::Housing : EBuilding::TradeGoods));
    for(int Count = Pick(6); Count > 0; Count--)
    {
        const int Product = PickProduct(Slot);
        if(Product >= ToIndex(EBuilding::Barracks))
        {
            City_Queue_Add(&Queue, static_cast<int16_t>(Product));
        }
    }
    for(int Count = Pick(3); Count > 0; Count--)
    {
        City_Queue_Toggle_Last(&Queue);
    }
    _CITIES[Slot].construction = Queue.products[0];
}


void FOldWorldTest::ChangeTown(int Slot)
{
    s_CITY & City = _CITIES[Slot];
    City.race = static_cast<int8_t>(Pick(NUM_RACES));
    City.population = static_cast<int8_t>(Maybe(20) ? 0 : (Maybe(25) ? (1 + Pick(3)) : (1 + Pick(MAX_CITY_POPULATION))));
    if((City.owner_idx == NEUTRAL_PLAYER_IDX) && Maybe(70))
    {
        City.population = static_cast<int8_t>(Pick(9));
    }
    City.size = static_cast<int8_t>((City.population + 3) / 4);
    City.farmer_count = static_cast<int8_t>(Maybe(80) ? Pick(City.population + 1) : (Pick(29) - 2));
    City.Pop_10s = static_cast<int16_t>((City.population == 0) ? (Pick(14) - 2) : Pick(100));
    City.food_units = static_cast<uint8_t>(Maybe(70) ? (City.population + Pick(10)) : Pick(30));
    City.production_units = static_cast<uint8_t>(Pick(Maybe(80) ? 60 : 256));
    City.gold_units = static_cast<uint8_t>(Pick(256));
    City.building_maintenance = static_cast<uint8_t>(Pick(60));
    City.research_units = static_cast<uint8_t>(Pick(60));
    City.mana_units = static_cast<uint8_t>(Pick(256));

    const int BuildingPercent = 10 + Pick(80);
    for(int Index = ToIndex(EBuilding::Barracks); Index < NUM_BUILDINGS; Index++)
    {
        const int Standing = (CanBeReplaced(Index) && Maybe(50)) ? bs_Replaced : (Maybe(90) ? bs_Built : bs_Removed);
        City.bldg_status[Index] = static_cast<int8_t>(Maybe(BuildingPercent) ? Standing : int{bs_NotBuilt});
    }
    for(int Index = 0; Index < ToIndex(ECityEnchantment::Nightshade); Index++)
    {
        City.enchantments[Index] = static_cast<int8_t>(Maybe(12) ? (1 + Pick(_num_players)) : 0);
    }
    City.enchantments[ToIndex(ECityEnchantment::Nightshade)] = static_cast<int8_t>(Maybe(30) ? Pick(9) : 0);
    for(int8_t & Bits : City.road_connections)
    {
        Bits = static_cast<int8_t>(Maybe(30) ? Pick(256) : 0);
    }

    _city_queues[Slot].count = 0;
    if(City.owner_idx == HUMAN_PLAYER_IDX)
    {
        FillQueue(Slot);
    }
    else
    {
        City.construction = static_cast<int16_t>(Maybe(70) ? PickProduct(Slot) : ToIndex(Maybe(50) ? EBuilding::Housing : EBuilding::TradeGoods));
    }
    if((City.population > 0) && Maybe(15))
    {
        // Settlers
        for(int Type = ToIndex(EUnitType::Trireme); Type < ToIndex(EUnitType::MagicSpirit); Type++)
        {
            const bool bCanSettle = (_unit_type_table[Type].Abilities & UA_CREATEOUTPOST) != 0;
            if(bCanSettle && (_unit_type_table[Type].race_type == City.race))
            {
                City.construction = static_cast<int16_t>(ToIndex(EBuilding::FirstUnit) + Type);
                _city_queues[Slot].count = 0;
            }
        }
    }
    if(City.owner_idx == HUMAN_PLAYER_IDX)
    {
        City_Queue_Sync(static_cast<int16_t>(Slot));
    }
    City.Prod_Accu = static_cast<int16_t>(Maybe(30) ? 0 : Pick(400));
}


void FOldWorldTest::FillGarrisons()
{
    const std::array Favorites = {Pick(_cities), Pick(_cities), Pick(_cities)};
    for(int Slot = 0; Slot < _units; Slot++)
    {
        s_UNIT & Unit = _UNITS[Slot];
        const s_CITY & City = _CITIES[Maybe(50) ? Favorites[static_cast<size_t>(Pick(3))] : Pick(_cities)];
        while((CountUnitsAt(Unit.wx, Unit.wy) > MAX_STACK - 1) || IsTownAt(Unit.wx, Unit.wy, Unit.wp))
        {
            Unit.wx = static_cast<int8_t>(Pick(WORLD_WIDTH));
            Unit.wy = static_cast<int8_t>(Pick(WORLD_HEIGHT));
        }
        const int Limit = (City.owner_idx == NEUTRAL_PLAYER_IDX) ? MAX_STACK : (MAX_STACK - 1);
        if(Maybe(70) && (CountUnitsAt(City.wx, City.wy) < Limit) && (Unit.Hero_Slot == ST_UNDEFINED))
        {
            Unit.wx = City.wx;
            Unit.wy = City.wy;
            Unit.wp = Maybe(95) ? City.wp : static_cast<int8_t>(1 - City.wp);
            Unit.owner_idx = Maybe(95) ? City.owner_idx : Unit.owner_idx;
        }
        Unit.in_tower = Maybe(5) ? ST_TRUE : ST_FALSE;
    }
}


void FOldWorldTest::MakeRoomInTowns()
{
    for(int Slot = 0; Slot < _units; Slot++)
    {
        s_UNIT & Unit = _UNITS[Slot];
        if(IsTownAt(Unit.wx, Unit.wy, Unit.wp) && (Unit.owner_idx != NEUTRAL_PLAYER_IDX) && (CountUnitsAt(Unit.wx, Unit.wy) >= MAX_STACK))
        {
            while(IsTownAt(Unit.wx, Unit.wy, Unit.wp) || (CountUnitsAt(Unit.wx, Unit.wy) >= MAX_STACK))
            {
                Unit.wx = static_cast<int8_t>(Pick(WORLD_WIDTH));
                Unit.wy = static_cast<int8_t>(Pick(WORLD_HEIGHT));
            }
        }
    }
}


void FOldWorldTest::AddUnits(int Count)
{
    while(_units < Count)
    {
        s_UNIT & Unit = _UNITS[_units];
        Unit = _UNITS[0];
        Unit.Hero_Slot = ST_UNDEFINED;
        Unit.type = static_cast<uint8_t>(ToIndex(EUnitType::BarbarianSwordsmen));
        Unit.owner_idx = NEUTRAL_PLAYER_IDX;
        do
        {
            Unit.wx = static_cast<int8_t>(Pick(WORLD_WIDTH));
            Unit.wy = static_cast<int8_t>(Pick(WORLD_HEIGHT));
            Unit.wp = static_cast<int8_t>(Pick(NUM_PLANES));
        }
        while(IsTownAt(Unit.wx, Unit.wy, Unit.wp) || (CountUnitsAt(Unit.wx, Unit.wy) >= MAX_STACK));
        OldGameBridge::AddUnitSlot();
    }
}


void FOldWorldTest::AddWhatIsRare()
{
    ChangeWizards();
    ChangeEvents();
    ChangeLand();
    MoveTowns();
    for(int Slot = 0; Slot < _cities; Slot++)
    {
        ChangeTown(Slot);
    }
    FillGarrisons();
}

} // namespace TownFakes
