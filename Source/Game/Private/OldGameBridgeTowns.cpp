#include "OldGameBridge.h"
#include "Hotseat.h"
#include "OldGameBridgeHelpers.h"
#include "OldGameTowns.h"
#include "OldGameWizards.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <optional>
#include <string>
#include <variant>
#include <vector>

#include "GENDRAW.h"
#include "LBX_Load.h"
#include "MOM_DAT.h"
#include "MOX_DAT.h"
#include "MOX_DEF.h"
#include "Util.h"

#include "AIBUILD.h"
#include "CITYCALC.h"
#include "City_ovr55.h"
#include "GameEvents.h"
#include "NEXTTURN.h"
#include "RACETYPE.h"
#include "Spells130.h"
#include "Spells132.h"
#include "Terrain.h"
#include "TownQueue.h"
#include "UNITTYPE.h"
#include "WZD_o059.h"
#include "WZD_o143.h"

static_assert(sizeof(s_CITY) == 114);
static_assert(sizeof(s_CITY_QUEUE) == 28);
static_assert(sizeof(s_FORTRESS) == 4);
static_assert(MaximumQueueLength == CITY_QUEUE_SIZE);
static_assert(ToIndex(ECityEnchantment::Nightshade) == NUM_CITY_ENCHANTMENTS - 1);

namespace
{

using namespace OldGameBridge;

constexpr int MineralBits = 0x0F;       // of the terrain special

// Which town of the module is in which slot of _CITIES
std::array<FCityId, NUM_CITIES> TownIds;

ITowns & Module()
{
    return GetSession().GetTowns();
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

std::string ReadName(const s_CITY & Old)
{
    return std::string(Old.name, strnlen(Old.name, LEN_CITY_NAME));
}

std::vector<FProduct> ReadQueue(const s_CITY_QUEUE & Old, int Count)
{
    assert((Count >= 0) && (Count <= CITY_QUEUE_SIZE));
    std::vector<FProduct> Queue;
    std::transform(Old.products, Old.products + Count, std::back_inserter(Queue), ToProduct);
    return Queue;
}

FTown ReadTown(int Slot)
{
    const s_CITY & Old = _CITIES[Slot];
    FTown Town;
    Town.Id = TownIds[static_cast<size_t>(Slot)];
    Town.Name = ReadName(Old);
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
    Town.Queue = ReadQueue(_city_queues[Slot], _city_queues[Slot].count);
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

ETownLeader ReadLeader(int Player)
{
    if(!Is_Person(Player))
    {
        return ETownLeader::Computer;
    }
    return (grand_vizier == ST_TRUE) ? ETownLeader::PersonWithVizier : ETownLeader::Person;
}

FCapital ReadCapital(int Player)
{
    const s_FORTRESS & Old = _FORTRESSES[Player];
    return FCapital{ToWizardId(Player), MakePosition(Old.wx, Old.wy, Old.wp), static_cast<ERace>(static_cast<int>(_players[Player].capital_race)),
        Old.active == ST_TRUE};
}

void WriteCapital(const FCapital & Capital)
{
    const int Player = ToPlayerIndex(Capital.Wizard);
    s_FORTRESS & Old = _FORTRESSES[Player];
    Old.wx.Refresh(static_cast<int8_t>(Capital.Position.Square.X));
    Old.wy.Refresh(static_cast<int8_t>(Capital.Position.Square.Y));
    Old.wp.Refresh(static_cast<int8_t>(Capital.Position.Plane));
    Old.active.Refresh(Capital.bHasFortress ? ST_TRUE : ST_FALSE);
    _players[Player].capital_race.Refresh(static_cast<uint8_t>(ToIndex(Capital.Race)));
}

// Contacts of players that do not exist stay.
uint8_t ToOldContacts(const FTown & Town, uint8_t Before)
{
    uint8_t Contacts = Before;
    for(int Player = 0; Player < _num_players; Player++)
    {
        const bool bIsKnown = std::find(Town.KnownBy.begin(), Town.KnownBy.end(), ToWizardId(Player)) != Town.KnownBy.end();
        const uint8_t Bit = static_cast<uint8_t>(1U << Player);
        Contacts = static_cast<uint8_t>(bIsKnown ? (Contacts | Bit) : (Contacts & ~Bit));
    }
    return Contacts;
}

// One of a window, or one of a town: then the module hears of it.
void ChangeQueue(const std::vector<FProduct> & Queue, s_CITY_QUEUE & Old)
{
    std::transform(Queue.begin(), Queue.end(), Old.products, ToOldProduct);
    Old.count = static_cast<int16_t>(Queue.size());
}

// Only the window
void WriteQueue(const std::vector<FProduct> & Queue, s_CITY_QUEUE & Old)
{
    const size_t Count = std::min<size_t>(Queue.size(), CITY_QUEUE_SIZE);
    Old.count.Refresh(static_cast<int16_t>(Count));
    for(size_t Index = 0; Index < Count; Index++)
    {
        Old.products[Index].Refresh(ToOldProduct(Queue[Index]));
    }
}

// Only the window. All that ITowns::Update() changes.
void WriteWork(const FTown & Town, s_CITY & Old)
{
    Old.farmer_count.Refresh(static_cast<int8_t>(Town.Farmers));
    Old.food_units.Refresh(static_cast<uint8_t>(Town.Output.Food));
    Old.production_units.Refresh(static_cast<uint8_t>(Town.Output.Production));
    Old.gold_units.Refresh(static_cast<uint8_t>(Town.Output.Gold));
    Old.building_maintenance.Refresh(static_cast<uint8_t>(Town.Output.Upkeep));
    Old.research_units.Refresh(static_cast<uint8_t>(Town.Output.Research));
    Old.mana_units.Refresh(static_cast<uint8_t>(Town.Output.Power));
}

// Only the window. What the module does not know stays: building status 3 for example, or what is behind the end of the name.
void WriteTown(const FTown & Town, int Slot)
{
    s_CITY & Old = _CITIES[Slot];
    if(ReadName(Old) != Town.Name)
    {
        Old.name.Refresh(Town.Name.c_str());
    }
    Old.race.Refresh(static_cast<int8_t>(ToIndex(Town.Race)));
    Old.wx.Refresh(static_cast<int8_t>(Town.Position.Square.X));
    Old.wy.Refresh(static_cast<int8_t>(Town.Position.Square.Y));
    Old.wp.Refresh(static_cast<int8_t>(Town.Position.Plane));
    Old.owner_idx.Refresh(static_cast<int8_t>(ToPlayerIndex(Town.Owner)));
    Old.population.Refresh(static_cast<int8_t>(Town.Population));
    Old.Pop_10s.Refresh(static_cast<int16_t>(Town.Growth));
    Old.size.Refresh(static_cast<int8_t>(Town.Size));
    for(size_t Index = 0; Index < Town.Buildings.size(); Index++)
    {
        if(ToState(Old.bldg_status[Index]) != Town.Buildings[Index])
        {
            Old.bldg_status[Index].Refresh(ToOldState(Town.Buildings[Index]));
        }
    }
    Old.bldg_cnt.Refresh(static_cast<int8_t>(Town.BuildingCount));
    if((Old.sold_building != ST_FALSE) != Town.bHasSoldBuilding)
    {
        Old.sold_building.Refresh(Town.bHasSoldBuilding ? ST_TRUE : ST_FALSE);
    }
    for(size_t Index = 0; Index < static_cast<size_t>(ToIndex(ECityEnchantment::Nightshade)); Index++)
    {
        Old.enchantments[Index].Refresh(static_cast<int8_t>(Town.Enchantments[Index].GetValue()));      // player index + 1, as the ID
    }
    Old.enchantments[ToIndex(ECityEnchantment::Nightshade)].Refresh(static_cast<int8_t>(Town.NightshadeCount));
    Old.construction.Refresh(ToOldProduct(Town.Product));
    Old.Prod_Accu.Refresh(static_cast<int16_t>(Town.Production));
    WriteQueue(Town.Queue, _city_queues[Slot]);
    WriteWork(Town, Old);
    Old.contacts.Refresh(ToOldContacts(Town, Old.contacts));
}

// Changes the buildings with status 3 in this slot, where the town has them as From. False when there is none.
bool SetFinishedAgain(FTown & Town, int Slot, EBuildingState From, EBuildingState To)
{
    bool bHasOne = false;
    for(size_t Index = 0; Index < Town.Buildings.size(); Index++)
    {
        if((_CITIES[Slot].bldg_status[Index] > bs_Removed) && (Town.Buildings[Index] == From))
        {
            Town.Buildings[Index] = To;
            bHasOne = true;
        }
    }
    return bHasOne;
}

void WriteProducts(int Slot)
{
    const FTown & Town = *Module().Find(TownIds[static_cast<size_t>(Slot)]);
    _CITIES[Slot].construction.Refresh(ToOldProduct(Town.Product));
    WriteQueue(Town.Queue, _city_queues[Slot]);
}

// The old code has changed this slot.
void TellModule(int Slot)
{
    FCityId & Id = TownIds[static_cast<size_t>(Slot)];
    if(Id.IsValid())
    {
        Module().Overwrite(ReadTown(Slot));
    }
    else
    {
        Id = Module().Adopt(ReadTown(Slot));
    }
}

void TellModuleOfCapital(int Player)
{
    if(Player < _num_players)
    {
        Module().SetCapital(ReadCapital(Player));
    }
}

FCityId GetTownId(int Slot)
{
    const FCityId Id = ToTownId(Slot);
    assert(Id.IsValid() && "the slot is still being filled, or behind the last town");
    return Id;
}

template<typename TAnswer>
TAnswer Ask(int Slot, TAnswer (ITowns::*Question)(FCityId, const FTownInput &) const)
{
    const FOverlandEnchantmentSet Enchantments = ReadOverlandEnchantments();
    return (Module().*Question)(GetTownId(Slot), ReadTownInput(Enchantments));
}

bool AreCapitalsAndLeadersInStep()
{
    for(int Player = 0; Player < NEUTRAL_PLAYER_IDX; Player++)
    {
        const std::optional<FCapital> Capital = Module().GetCapital(ToWizardId(Player));
        if(Capital != ((Player < _num_players) ? std::optional(ReadCapital(Player)) : std::nullopt))
        {
            return false;
        }
        if((Player < _num_players) && (Module().GetLeader(ToWizardId(Player)) != ReadLeader(Player)))
        {
            return false;
        }
    }
    return true;
}


int ToTownSlot(FCityId Town)
{
    const auto End = TownIds.begin() + _cities;
    const auto Found = std::find(TownIds.begin(), End, Town);
    return (Found != End) ? static_cast<int>(std::distance(TownIds.begin(), Found)) : ST_UNDEFINED;
}


// The messages of a turn have room for so many of each kind. More are not told.
constexpr int MaximumReports = 20;

template<typename TSlot>
void AddMessage(TSlot (&Slots)[MaximumReports], int8_t & Count, int Slot)
{
    if(Count < MaximumReports)
    {
        Slots[Count] = static_cast<TSlot>(Slot);
        Count++;
    }
}

void AddLostTown(const std::string & Name)
{
    constexpr int NameLength = 20;
    static_assert(sizeof(MSG_CityLost_Names) == static_cast<size_t>(MaximumReports) * NameLength);
    if(MSG_CityLost_Count < MaximumReports)
    {
        char * const Text = &MSG_CityLost_Names[MSG_CityLost_Count * NameLength];
        Text[Name.copy(Text, NameLength - 1)] = 0;
        MSG_CityLost_Count++;
    }
}

void AddFinishedBuilding(int Slot, EBuilding Building)
{
    if(g_bldg_msg_ctr < MaximumReports)
    {
        MSG_Building_Complete[g_bldg_msg_ctr].city_idx = static_cast<int8_t>(Slot);
        MSG_Building_Complete[g_bldg_msg_ctr].bldg_type_idx = static_cast<int16_t>(ToIndex(Building));
        g_bldg_msg_ctr++;
    }
}

void TellAboutTooManyUnits(const std::string & TownName)
{
    constexpr int TextLength = 150;
    std::array<char, TextLength> Start = {};
    static char MessageFile[] = "message";
    LBX_Load_Data_Static(MessageFile, 0, reinterpret_cast<SAMB_ptr>(Start.data()), 66, 1, TextLength);     // "Maximum number of units exceeded in "
    std::string Text = std::string(Start.data(), strnlen(Start.data(), Start.size())) + TownName
        + ". You must disband some units if you wish to build or summon any more.";
    Tell_Person(Text);
}

void OnBuildingFinished(int Slot, EBuilding Building, bool bIsOfPerson)
{
    s_CITY & Old = _CITIES[Slot];
    TOldTownField<int8_t> & Status = Old.bldg_status[ToIndex(Building)];
    if(Status >= bs_Removed)
    {
        // Original bug: one that was removed in this turn becomes 3, which means nothing to anyone. For the module it stays removed.
        Status.Refresh(static_cast<int8_t>(Status + 1));
    }
    if(!bIsOfPerson)
    {
        return;
    }
    if(Building == EBuilding::Oracle)
    {
        constexpr int16_t Range = 6;
        Set_Square_Explored_Flags_Range(Old.wx, Old.wy, Old.wp, Range);
    }
    AddFinishedBuilding(Slot, Building);
}

// While the towns grow. The slot of the town is still as it was before its turn.
void OnTownReport(const FGameEvent & Event)
{
    const FTownReport * const Report = std::get_if<FTownReport>(&Event);
    if(Report == nullptr)
    {
        return;
    }
    const int Slot = ToTownSlot(Report->Town);
    const FSeatGuard Seat(ToPlayerIndex(Report->Owner));        // the message is for the owner
    const bool bIsOfPerson = (ToPlayerIndex(Report->Owner) == HUMAN_PLAYER_IDX);
    if((Report->Kind == FTownReport::EKind::ProductFinished) && (Report->Product.Kind == FProduct::EKind::Building))
    {
        OnBuildingFinished(Slot, Report->Product.Building, bIsOfPerson);
    }
    if(!bIsOfPerson)
    {
        return;
    }
    switch(Report->Kind)
    {
        case FTownReport::EKind::Grew:
            AddMessage(MSG_CityGrowth_Array, MSG_CityGrowth_Count, Slot);
            break;
        case FTownReport::EKind::Shrank:
            AddMessage(MSG_CityDeath_Array, MSG_CityDeath_Count, Slot);
            break;
        case FTownReport::EKind::BecameTown:
            AddMessage(MSG_CityGained_Array, MSG_CityGained_Count, Slot);
            break;
        case FTownReport::EKind::Deserted:
            AddLostTown(Report->Name);
            break;
        case FTownReport::EKind::TooManyUnits:
            TellAboutTooManyUnits(Report->Name);
            break;
        default:
            break;
    }
}

// As Destroy_City(), for one that the module has destroyed already
void CleanUpAfterTown(const FTown & Town)
{
    const int Slot = ToTownSlot(Town.Id);
    WriteTown(Town, Slot);      // The last slot keeps what was in it, also in the save.
    City_Remove_Road(Town.Position.Square.X, Town.Position.Square.Y, static_cast<int16_t>(Town.Position.Plane));
    RemoveTownSlot(Slot);
    City_Delete_Building_Complete_Messages(static_cast<int16_t>(Slot));
    Reset_City_Area_Bitfields();
    Reset_City_Road_Connection_Bitfields();
}

int16_t WriteTown(FCityId Town)
{
    const int Slot = ToTownSlot(Town);
    WriteTown(*Module().Find(Town), Slot);
    return static_cast<int16_t>(Slot);
}

// One of them can destroy an outpost. Then the next town at this slot gets the rest, but not the slot behind the last town.
void ApplyTownEnchantments(int16_t Slot)
{
    struct FEffect
    {
        ECityEnchantment Enchantment;
        void (*Apply)(int16_t);
    };
    constexpr std::array<FEffect, 5> Effects = {{
        {ECityEnchantment::Consecration, Apply_Consecration},
        {ECityEnchantment::StreamOfLife, Apply_Stream_Of_Life},
        {ECityEnchantment::ChaosRift, Apply_Chaos_Rift},
        {ECityEnchantment::GaiasBlessing, Apply_Gaias_Blessing},
        {ECityEnchantment::Nightshade, Apply_Nightshade_Dispel},
    }};
    for(const FEffect & Effect : Effects)
    {
        if((Slot < _cities) && (_CITIES[Slot].enchantments[ToIndex(Effect.Enchantment)] > 0))
        {
            Effect.Apply(Slot);
        }
    }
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

    std::vector<FMapPosition> GetConnectedTowns(FMapPosition Position) const override
    {
        std::vector<FMapPosition> Connected;
        const int From = FindTownSlot(Position);
        if(From >= 0)
        {
            const uint8_t * Roads = reinterpret_cast<const uint8_t *>(&_CITIES[From].road_connections[0]);
            for(int To = 0; To < _cities; To++)
            {
                if(Test_Bit_Field(static_cast<int16_t>(To), Roads) != ST_FALSE)
                {
                    Connected.push_back(MakePosition(_CITIES[To].wx, _CITIES[To].wy, _CITIES[To].wp));
                }
            }
        }
        return Connected;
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
    TownIds = {};
    _cities_writable = static_cast<int16_t>(Towns.size());
    for(size_t Slot = 0; Slot < Towns.size(); Slot++)
    {
        assert(Towns[Slot].Id.IsValid());
        TownIds[Slot] = Towns[Slot].Id;
        WriteTown(Towns[Slot], static_cast<int>(Slot));
    }
    if(HasSession())
    {
        Module().TakeOver(ReadTowns(), ReadCapitals());
    }
}


FCityId OldGameBridge::ToTownId(int Slot)
{
    const bool bIsTown = (Slot >= 0) && (Slot < _cities);
    return bIsTown ? TownIds[static_cast<size_t>(Slot)] : FCityId();
}


void OldGameBridge::TakeOverTowns()
{
    TownIds = {};
    for(int Slot = 0; Slot < _cities; Slot++)
    {
        TownIds[static_cast<size_t>(Slot)] = FCityId(static_cast<uint32_t>(Slot + 1));
    }
    Module().TakeOver(ReadTowns(), ReadCapitals());
    for(int Player = 0; Player < _num_players; Player++)
    {
        const FWizardId Wizard = ToWizardId(Player);
        Module().SetLeader(Wizard, ReadLeader(Player));
        Module().SetBonus(Wizard, ReadTownBonus(Wizard));
    }
}


void OldGameBridge::RefreshTowns()
{
    for(int Slot = _cities - 1; Slot >= 0; Slot--)
    {
        if(Module().Find(TownIds[static_cast<size_t>(Slot)]) == nullptr)
        {
            RemoveTownSlot(Slot);
        }
    }
    const std::vector<FCityId> Ids = Module().GetAll();
    assert(Ids.size() <= NUM_CITIES);
    for(size_t Index = 0; Index < Ids.size(); Index++)
    {
        const int Slot = static_cast<int>(Index);
        const bool bIsNew = (Slot >= _cities);
        if(bIsNew)
        {
            _cities_writable++;
            TownIds[Index] = Ids[Index];
        }
        assert((TownIds[Index] == Ids[Index]) && "new towns go to the end");
        const FTown & Town = *Module().Find(Ids[Index]);
        if(bIsNew || !(Town == ReadTown(Slot)))
        {
            WriteTown(Town, Slot);
        }
    }
    for(int Player = 0; Player < _num_players; Player++)
    {
        const std::optional<FCapital> Capital = Module().GetCapital(ToWizardId(Player));
        if(Capital && !(*Capital == ReadCapital(Player)))
        {
            WriteCapital(*Capital);
        }
    }
}


bool OldGameBridge::AreTownsInStep()
{
    const std::vector<FCityId> Ids = Module().GetAll();
    if(Ids.size() != static_cast<size_t>(_cities))
    {
        return false;
    }
    for(size_t Index = 0; Index < Ids.size(); Index++)
    {
        // The IDs are compared with the towns.
        if(!(*Module().Find(Ids[Index]) == ReadTown(static_cast<int>(Index))))
        {
            return false;
        }
    }
    return AreCapitalsAndLeadersInStep();
}


void OldGameBridge::UpdateTown(int Slot)
{
    const FCityId Id = GetTownId(Slot);
    const FOverlandEnchantmentSet Enchantments = ReadOverlandEnchantments();
    Module().Update(Id, ReadTownInput(Enchantments));
    WriteWork(*Module().Find(Id), _CITIES[Slot]);
}


const FTown & OldGameBridge::GetTown(int Slot)
{
    return *Module().Find(GetTownId(Slot));
}


int16_t OldGameBridge::ShowTown(const FTown & Town)
{
    assert(_cities < MAX_CITY_COUNT);
    WriteTown(Town, _cities);
    return _cities;
}


int16_t OldGameBridge::CountRebels(int Slot)
{
    const int Rebels = Ask(Slot, &ITowns::GetRebels);
    s_CITY & Old = _CITIES[Slot];
    if((Old.farmer_count + Rebels) > Old.population)
    {
        Old.farmer_count = Old.population;
    }
    else if(Old.farmer_count < 0)
    {
        Old.farmer_count = 0;
    }
    return static_cast<int16_t>(Rebels);
}


int16_t OldGameBridge::CountMinimumFarmers(int Slot)
{
    return static_cast<int16_t>(Ask(Slot, &ITowns::GetMinimumFarmers));
}


int16_t OldGameBridge::GetMaximumPopulation(int Slot)
{
    return static_cast<int16_t>(Ask(Slot, &ITowns::GetMaximumPopulation));
}


int16_t OldGameBridge::GetPopulationGrowth(int Slot)
{
    const FTownGrowth Answer = Ask(Slot, &ITowns::GetPopulationGrowth);
    _CITIES[Slot].farmer_count = static_cast<int8_t>(Answer.Farmers);
    return static_cast<int16_t>(Answer.Growth);
}


void OldGameBridge::GetDetails(int Slot, ETownResource Resource, int16_t * Lines)
{
    const FOverlandEnchantmentSet Enchantments = ReadOverlandEnchantments();
    const FTownDetails Details = Module().GetDetails(GetTownId(Slot), Resource, ReadTownInput(Enchantments));
    std::transform(Details.begin(), Details.end(), Lines, [](int Line) { return static_cast<int16_t>(Line); });
}


int16_t OldGameBridge::GetCost(int Slot, int Product)
{
    const FOverlandEnchantmentSet Enchantments = ReadOverlandEnchantments();
    return static_cast<int16_t>(Module().GetCost(GetTownId(Slot), ToProduct(Product), ReadTownInput(Enchantments)));
}


int16_t OldGameBridge::GetCostLeft(int Slot, int Product)
{
    return std::max<int16_t>(static_cast<int16_t>(GetCost(Slot, Product) - _CITIES[Slot].Prod_Accu), 0);
}


int16_t OldGameBridge::GetCostToBuy(int Slot)
{
    // Original bug: 16 bits are not enough for the production that independent towns start with.
    return static_cast<int16_t>(Ask(Slot, &ITowns::GetCostToBuy));
}


bool OldGameBridge::CanProduce(int Slot, int Product, const s_CITY_QUEUE & Queue, int QueuedCount)
{
    const FOverlandEnchantmentSet Enchantments = ReadOverlandEnchantments();
    return Module().CanProduce(GetTownId(Slot), ToProduct(Product), ReadQueue(Queue, QueuedCount), ReadTownInput(Enchantments));
}


bool OldGameBridge::HasLandFor(int Slot, int Building)
{
    return Module().HasLandFor(GetTownId(Slot), static_cast<EBuilding>(Building), GetTownMap());
}


bool OldGameBridge::AddToQueue(s_CITY_QUEUE & Queue, int Product)
{
    std::vector<FProduct> Products = ReadQueue(Queue, Queue.count);
    const bool bIsAdded = AddProduct(Products, ToProduct(Product));
    ChangeQueue(Products, Queue);
    return bIsAdded;
}


void OldGameBridge::RemoveFromQueue(s_CITY_QUEUE & Queue, int Place)
{
    assert(Place >= 0);
    std::vector<FProduct> Products = ReadQueue(Queue, Queue.count);
    RemoveProduct(Products, static_cast<size_t>(Place));
    ChangeQueue(Products, Queue);
}


void OldGameBridge::ChangeLastInQueue(s_CITY_QUEUE & Queue)
{
    std::vector<FProduct> Products = ReadQueue(Queue, Queue.count);
    ChangeLast(Products);
    ChangeQueue(Products, Queue);
}


void OldGameBridge::RemoveImpossible(s_CITY_QUEUE & Queue, int Slot)
{
    const FCityId Id = GetTownId(Slot);
    const FOverlandEnchantmentSet Enchantments = ReadOverlandEnchantments();
    const FTownInput Input = ReadTownInput(Enchantments);
    std::vector<FProduct> Products = ReadQueue(Queue, Queue.count);
    ::RemoveImpossible(Products, [&](const FProduct & Product, const std::vector<FProduct> & Before) { return Module().CanProduce(Id, Product, Before, Input); });
    ChangeQueue(Products, Queue);
}


void OldGameBridge::SetQueue(int Slot, const s_CITY_QUEUE & Queue)
{
    const FCityId Id = GetTownId(Slot);
    const FOverlandEnchantmentSet Enchantments = ReadOverlandEnchantments();
    if(Module().SetQueue(Id, ReadQueue(Queue, Queue.count), ReadTownInput(Enchantments)) != EActionResult::Done)
    {
        // An outpost: a late message can open the window of the wrong town. The original took every queue.
        _city_queues[Slot] = Queue;
        _CITIES[Slot].construction = Queue.products[0];
        UpdateTown(Slot);
        return;
    }
    WriteProducts(Slot);
    WriteWork(*Module().Find(Id), _CITIES[Slot]);
}


void OldGameBridge::SynchronizeQueue(int Slot)
{
    Module().SynchronizeQueue(GetTownId(Slot));
    WriteProducts(Slot);
}


void OldGameBridge::DropImpossibleProducts(int Slot)
{
    const FOverlandEnchantmentSet Enchantments = ReadOverlandEnchantments();
    Module().DropImpossibleProducts(GetTownId(Slot), ReadTownInput(Enchantments));
    WriteProducts(Slot);
}


void OldGameBridge::Buy(int Player, int Slot)
{
    const FCityId Id = GetTownId(Slot);
    const FOverlandEnchantmentSet Enchantments = ReadOverlandEnchantments();
    if((_CITIES[Slot].owner_idx == Player) && (Module().Buy(Id, ReadTownInput(Enchantments)) == EActionResult::Done))
    {
        _CITIES[Slot].Prod_Accu.Refresh(static_cast<int16_t>(Module().Find(Id)->Production));
        return;
    }
    // The module refuses, but the original goes on: a computer player looks at his gold with 16 bits and can end up with too little,
    // a late message can open the window of a town of somebody else, and what has no price costs nothing.
    const int16_t Price = GetCostToBuy(Slot);
    _players[Player].gold_reserve -= Price;
    _CITIES[Slot].Prod_Accu += GetCostLeft(Slot, _CITIES[Slot].construction);
}


FSellAnswer OldGameBridge::CanSell(int Slot, int Building)
{
    const FCityId Id = GetTownId(Slot);
    // As the old code sees the town, only for this question:
    const FTown Town = *Module().Find(Id);
    FTown Asked = Town;
    Asked.bHasSoldBuilding = false;     // a new world has neither yes nor no there until the first turn is over, which is no reason to refuse
    if(_CITIES[Slot].bldg_status[Building] > bs_Removed)
    {
        Asked.Buildings[static_cast<size_t>(Building)] = EBuildingState::Built;     // status 3 is still in the picture of the town
    }
    Module().Overwrite(Asked);
    const FSellAnswer Answer = Module().CanSell(Id, static_cast<EBuilding>(Building));
    Module().Overwrite(Town);
    return Answer;
}


void OldGameBridge::Sell(int Slot, int Building)
{
    const FCityId Id = GetTownId(Slot);
    s_CITY & Old = _CITIES[Slot];
    const FOverlandEnchantmentSet Enchantments = ReadOverlandEnchantments();
    Old.sold_building = ST_FALSE;       // see CanSell()
    const bool bIsLedByComputer = (Module().GetLeader(ToWizardId(Old.owner_idx)) == ETownLeader::Computer);
    if(!bIsLedByComputer && (Module().Sell(Id, static_cast<EBuilding>(Building), ReadTownInput(Enchantments)) == EActionResult::Done))
    {
        WriteTown(*Module().Find(Id), Slot);
        return;
    }
    // Building status 3, or a late message has opened the window of a town of somebody else: the original treats it as one of a person.
    const int Price = CanSell(Slot, Building).Gold;
    if(City_Remove_Building(static_cast<int16_t>(Building), static_cast<int16_t>(Slot)) == ST_TRUE)
    {
        AddGold(Old.owner_idx, Price);
    }
    DropImpossibleProducts(Slot);
    UpdateTown(Slot);
    Old.sold_building = ST_TRUE;
}


void OldGameBridge::GrowTowns()
{
    const FOverlandEnchantmentSet Enchantments = ReadOverlandEnchantments();
    FTownInput Input = ReadTownInput(Enchantments);
    FTownTurnCalls Calls;
    // Original bug: the boom stays in its slot, so when a town disappears, another one gets it.
    const auto FollowBoom = [&] { Input.GrowingTown = ReadTownInput(Enchantments).GrowingTown; };
    Calls.AfterTown = [&](FCityId Town)
    {
        ApplyTownEnchantments(WriteTown(Town));
        FollowBoom();
    };
    Calls.HasNoRoom = [](FUnitId Unit) { Send_Unit_Away(ToUnitSlot(Unit)); };
    Calls.ChooseProduct = [](FCityId Town) { Player_Colony_Autobuild_HP(WriteTown(Town)); };
    Calls.TownIsGone = [&](const FTown & Town)
    {
        CleanUpAfterTown(Town);
        FollowBoom();
    };
    const FDelegateHandle Messages = GetSession().GetEvents().Add(OnTownReport);
    Module().Grow(Input, Calls);
    RefreshTowns();
}


void OldGameBridge::ForgetRemovedBuildings()
{
    // Building status 3 stays for good. The module must not forget those, or put back what they have replaced, so it does not see them meanwhile.
    std::vector<int> TownsWithHidden;
    for(int Slot = 0; Slot < _cities; Slot++)
    {
        FTown Town = *Module().Find(GetTownId(Slot));
        if(SetFinishedAgain(Town, Slot, EBuildingState::Removed, EBuildingState::NotBuilt))
        {
            Module().Overwrite(Town);
            TownsWithHidden.push_back(Slot);
        }
    }
    Module().ForgetRemovedBuildings();
    Module().AllowSelling(ToWizardId(_current_player_idx));
    for(const int Slot : TownsWithHidden)
    {
        FTown Town = *Module().Find(GetTownId(Slot));
        SetFinishedAgain(Town, Slot, EBuildingState::NotBuilt, EBuildingState::Removed);    // unless one that had replaced it is gone
        Module().Overwrite(Town);
    }
    for(int Slot = 0; Slot < _cities; Slot++)
    {
        const FTown & Town = *Module().Find(GetTownId(Slot));
        if(!(Town == ReadTown(Slot)))
        {
            WriteTown(Town, Slot);
        }
    }
}


void OldGameBridge::AddTownSlot()
{
    assert(_cities < NUM_CITIES);
    TownIds[static_cast<size_t>(_cities)] = FCityId();
    _cities_writable++;
    if(HasSession())
    {
        TellModule(_cities - 1);
    }
}


void OldGameBridge::RemoveTownSlot(int Slot)
{
    assert((Slot >= 0) && (Slot < _cities));
    const auto Removed = TownIds.begin() + Slot;
    if(HasSession())
    {
        Module().Forget(*Removed);
    }
    const size_t Behind = static_cast<size_t>(_cities - 1 - Slot);
    std::copy(Removed + 1, Removed + 1 + static_cast<std::ptrdiff_t>(Behind), Removed);
    std::memmove(static_cast<void *>(_CITIES + Slot), _CITIES + Slot + 1, Behind * sizeof(s_CITY));
    std::memmove(static_cast<void *>(_city_queues + Slot), _city_queues + Slot + 1, Behind * sizeof(s_CITY_QUEUE));
    _cities_writable--;
    TownIds[static_cast<size_t>(_cities)] = FCityId();
}


void OldGameBridge::SetGrandVizier(bool bIsOn)
{
    grand_vizier = bIsOn ? ST_TRUE : ST_FALSE;
    Module().SetLeader(ToWizardId(HUMAN_PLAYER_IDX), ReadLeader(HUMAN_PLAYER_IDX));
}


std::vector<FCapital> OldGameBridge::ReadCapitals()
{
    std::vector<FCapital> Capitals;
    for(int Player = 0; Player < _num_players; Player++)
    {
        Capitals.push_back(ReadCapital(Player));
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
    if(!Wizard.IsValid() || (Is_Person(ToPlayerIndex(Wizard))))
    {
        return {};
    }
    const s_DIFFICULTY_MODIFIERS & Old = difficulty_modifiers_table[_difficulty];
    return FTownBonus{Old.population_growth, Old.food, Old.production, Old.gold, Old.maintenance, Old.research, Old.mana};
}


void OnOldTownChanged(const void * Field)
{
    if(!HasSession())
    {
        return;
    }
    const size_t TownCount = static_cast<size_t>(_cities);
    if(const std::optional<size_t> Town = FindOffset(Field, _CITIES, TownCount))
    {
        TellModule(static_cast<int>(*Town / sizeof(s_CITY)));
    }
    else if(const std::optional<size_t> Queue = FindOffset(Field, _city_queues, TownCount))
    {
        TellModule(static_cast<int>(*Queue / sizeof(s_CITY_QUEUE)));
    }
    else if(const std::optional<size_t> Fortress = FindOffset(Field, _FORTRESSES, NUM_FORTRESSES))
    {
        TellModuleOfCapital(static_cast<int>(*Fortress / sizeof(s_FORTRESS)));
    }
    else if(const std::optional<size_t> Wizard = FindOffset(Field, _players, NUM_PLAYERS))
    {
        TellModuleOfCapital(static_cast<int>(*Wizard / sizeof(s_WIZARD)));
    }
    // Anything else is a copy, or a slot that is still being filled.
}
