// What a person does in the window of a town: every picture, and the town and the world afterwards, as the old code had it.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "Buildings.h"
#include "CityEnchantments.h"
#include "OldGameBridge.h"
#include "OldGameTowns.h"
#include "OldGameUnits.h"
#include "TownDefs.h"

#include "MOM_DAT.h"
#include "MOX_DAT.h"
#include "MOX_DEF.h"
#include "MOX_T4.h"
#include "Fonts.h"
#include "Graphics.h"
#include "Mouse.h"
#include "STU_GARB.h"
#include "VideoPages.h"
#include "random.h"

#include "CityList.h"
#include "CityScr.h"
#include "WZD_o059.h"
#include "Explore.h"
#include "Hotseat.h"
#include "KnownWorld.h"
#include "LOADSAVE.h"
#include "LoadScr.h"
#include "City_ovr55.h"
#include "MainScr_Maps.h"
#include "MOM_SCR.h"
#include "NEXTTURN.h"
#include "Outpost.h"
#include "ProdScr.h"
#include "UNITTYPE.h"

#include "Support/ExpectedText.h"
#include "Support/OldGame.h"

// Without a header in the old code.
extern int16_t cityscape_bldg_anim_itr;
extern int16_t cityscape_water_anim_itr;
extern int16_t cityscape_wall_anim_itr;
extern int16_t terrain_anim_ctr;
extern int16_t road_anim_ctr;
extern int16_t node_anim_ctr;
extern int16_t map_anim_cycle;

namespace
{

constexpr uint32_t Seed = 12345;
constexpr int16_t Person = 0;
constexpr int16_t Town = 0;
constexpr int FramesPerInput = 16;      // with 8, a question is not there yet after a click

constexpr FInput Buy{'B'};
constexpr FInput BuyButton{0, 228, 189};
constexpr FInput Change{'C'};
constexpr FInput Cancel{'C'};           // in the production window
constexpr FInput Ok{'O'};
constexpr FInput ShowUnits{0, 213, 186};
constexpr FInput Yes{'Y'};
constexpr FInput No{'N'};
constexpr FInput Escape{27};

constexpr FInput Barracks{0, 143, 160};
constexpr FInput Shrine{0, 175, 126};
constexpr FInput Granary{0, 173, 152};

constexpr FInput Resource(int Row)
{
    return FInput{0, 12, static_cast<int16_t>(56 + (8 * Row))};
}

constexpr FInput Citizen(int Number)
{
    return FInput{0, static_cast<int16_t>(12 + (9 * Number)), 34};
}

constexpr FInput InQueue(int Row)
{
    return FInput{0, 35, static_cast<int16_t>(9 + (14 * Row))};
}

constexpr FInput InList(int Row)
{
    return FInput{0, 280, static_cast<int16_t>(9 + (14 * Row))};
}

struct FVisit
{
    std::string Name;
    std::vector<FInput> Inputs;
    std::function<void()> Prepare;
    std::function<void()> Check;        // that the inputs have done something
    int TurnCount = 0;
    std::function<void()> CheckAfterTurns = nullptr;
};

int CountRebels()
{
    return OldGameBridge::CountRebels(Town);
}

int GetGold()
{
    return static_cast<int>(_players[Person].gold_reserve);
}

int GetProduct()
{
    return static_cast<int>(_CITIES[Town].construction);
}

int GetProduction()
{
    return static_cast<int>(_CITIES[Town].Prod_Accu);
}

int GetFarmers()
{
    return static_cast<int>(_CITIES[Town].farmer_count);
}

int GetBuilding(EBuilding Building)
{
    return static_cast<int>(_CITIES[Town].bldg_status[ToIndex(Building)]);
}

int GetEnchantment(int Slot, ECityEnchantment Enchantment)
{
    return static_cast<int>(_CITIES[Slot].enchantments[ToIndex(Enchantment)]);
}

// Wizard casts it on the town.
void Enchant(int Slot, ECityEnchantment Enchantment, int Wizard)
{
    _CITIES[Slot].enchantments[ToIndex(Enchantment)] = static_cast<int8_t>(Wizard + 1);
}

int CountUnits()
{
    int Count = 0;
    for(int Slot = 0; Slot < _units; Slot++)
    {
        if(_UNITS[Slot].owner_idx == Person)
        {
            Count++;
        }
    }
    return Count;
}

std::vector<int> GetQueue()
{
    std::vector<int> Queue;
    for(int Place = 0; Place < static_cast<int>(_city_queues[Town].count); Place++)
    {
        Queue.push_back(static_cast<int>(_city_queues[Town].products[Place]));
    }
    return Queue;
}

std::vector<int> MakeQueue(const std::vector<EBuilding> & Products)
{
    std::vector<int> Queue;
    for(const EBuilding Product : Products)
    {
        Queue.push_back(ToIndex(Product));
    }
    return Queue;
}

void SetBuilding(EBuilding Building, int Status)
{
    _CITIES[Town].bldg_status[ToIndex(Building)] = static_cast<int8_t>(Status);
}

void Build(EBuilding Building)
{
    SetBuilding(Building, bs_Built);
}

constexpr int ToProduct(EUnitType Type)
{
    return ToIndex(EBuilding::FirstUnit) + ToIndex(Type);
}

int FindUnitOfTown(const std::string & Name)
{
    for(int Type = NUM_HERO_TYPES; Type < NUM_UNIT_TYPES; Type++)
    {
        if((_unit_type_table[Type].race_type == _CITIES[Town].race) && (Name == *_unit_type_table[Type].name))
        {
            return ToIndex(EBuilding::FirstUnit) + Type;
        }
    }
    ADD_FAILURE() << "no " << Name;
    return ToIndex(EBuilding::Housing);
}

int GetSpearmen()
{
    return FindUnitOfTown("Spearmen");
}

// As in an old save
void LeaveWithoutQueue(int Product)
{
    _city_queues[Town].count = 0;
    _CITIES[Town].construction = static_cast<int16_t>(Product);
}

void SetQueue(const std::vector<int> & Products)
{
    _city_queues[Town].count = static_cast<int16_t>(Products.size());
    for(size_t Place = 0; Place < Products.size(); Place++)
    {
        _city_queues[Town].products[Place] = static_cast<int16_t>(Products[Place]);
    }
    _CITIES[Town].construction = static_cast<int16_t>(Products.front());
}

void FillGarrison()
{
    int Count = static_cast<int>(std::count_if(_UNITS, _UNITS + _units,
        [](const s_UNIT & Unit) { return (Unit.wx == _CITIES[Town].wx) && (Unit.wy == _CITIES[Town].wy) && (Unit.wp == _CITIES[Town].wp); }));
    for(; Count < MAX_STACK; Count++)
    {
        s_UNIT & Unit = _UNITS[_units];
        Unit = _UNITS[0];
        Unit.type = static_cast<uint8_t>(GetSpearmen() - ToIndex(EBuilding::FirstUnit));
        Unit.Hero_Slot = ST_UNDEFINED;
        Unit.owner_idx = Person;
        Unit.wx = static_cast<int>(_CITIES[Town].wx);
        Unit.wy = static_cast<int>(_CITIES[Town].wy);
        Unit.wp = static_cast<int>(_CITIES[Town].wp);
        OldGameBridge::AddUnitSlot();
    }
}

void MakeRebels()
{
    _players[Person].tax_rate = 5;
}

void PrepareTown()
{
    _CITIES[Town].population = 8;
    _CITIES[Town].farmer_count = 4;
    _CITIES[Town].construction = ToIndex(EBuilding::Library);
    Build(EBuilding::Smithy);
    Build(EBuilding::Granary);
    Build(EBuilding::Shrine);
    Build(EBuilding::Marketplace);
    _players[Person].gold_reserve = 3000;
}

// What the visit before has left on the screen or in motion.
void ResetScreen()
{
    _city_idx = Town;
    _map_plane = _CITIES[Town].wp;
    _map_x = 0;
    _map_y = 0;
    _prev_world_x = 0;
    _prev_world_y = 0;
    _unit_stack_count = 0;
    city_enchantment_display_first = 0;
    m_citylist_first_item = 0;
    cityscape_bldg_anim_itr = 0;
    cityscape_water_anim_itr = 0;
    cityscape_wall_anim_itr = 0;
    terrain_anim_ctr = 0;
    road_anim_ctr = 0;
    node_anim_ctr = 0;
    map_anim_cycle = 0;
    reduced_map_mark_cycle = 0;
    Set_Pointer_Position(319, 0);
    // Shadows are drawn with colors that were mixed from the palette of the window before.
    Load_Palette(0, ST_UNDEFINED, ST_NULL);
    Apply_Palette();
    Calculate_Remap_Colors();
}

std::string DescribeTown(int Slot)
{
    const s_CITY & City = _CITIES[Slot];
    std::ostringstream Text;
    Text << "town " << static_cast<const char *>(City.name) << " owner " << static_cast<int>(City.owner_idx)
        << " population " << static_cast<int>(City.population) << " farmers " << static_cast<int>(City.farmer_count)
        << " sold " << static_cast<int>(City.sold_building) << " gold " << GetGold() << " units " << CountUnits() << "\n";
    Text << "product " << static_cast<int>(City.construction) << " production " << static_cast<int>(City.Prod_Accu) << " queue";
    for(int Place = 0; Place < static_cast<int>(_city_queues[Slot].count); Place++)
    {
        Text << " " << static_cast<int>(_city_queues[Slot].products[Place]);
    }
    Text << "\nearns food " << static_cast<int>(City.food_units) << " production " << static_cast<int>(City.production_units)
        << " gold " << static_cast<int>(City.gold_units) << "-" << static_cast<int>(City.building_maintenance)
        << " mana " << static_cast<int>(City.mana_units) << " research " << static_cast<int>(City.research_units) << "\nbuildings";
    for(int Building = ToIndex(EBuilding::Barracks); Building < ToIndex(EBuilding::Count); Building++)
    {
        if(City.bldg_status[Building] != bs_NotBuilt)
        {
            Text << " " << Building << ":" << static_cast<int>(City.bldg_status[Building]);
        }
    }
    Text << "\n";
    return Text.str();
}

std::string PlayVisit(const FVisit & Visit, const std::function<void()> & ShowWindow)
{
    SCOPED_TRACE(Visit.Name);
    PrepareTown();
    if(Visit.Prepare)
    {
        Visit.Prepare();
    }
    OldGameBridge::TakeOverGame();
    ResetScreen();
    Set_Random_Seed(4711);
    Set_Stack_Garbage_Seed(4711);

    std::string Text = "== " + Visit.Name + "\n";
    const std::string Pictures = FOldGame::UseWindows(ShowWindow, Visit.Inputs, FramesPerInput);
    EXPECT_EQ(static_cast<size_t>(std::count(Pictures.begin(), Pictures.end(), '\n')), Visit.Inputs.size()) << "closed too early or too late";
    EXPECT_TRUE(OldGameBridge::AreTownsInStep());
    const int Slot = _city_idx;
    Text += Pictures + DescribeTown(Slot);
    if(Visit.Check)
    {
        Visit.Check();
    }
    for(int Turn = 0; Turn < Visit.TurnCount; Turn++)
    {
        FOldGame::PlayTurn();
        EXPECT_TRUE(OldGameBridge::AreTownsInStep()) << "after turn " << Turn;
        Text += "turn\n" + DescribeTown(Slot);
    }
    if(Visit.CheckAfterTurns)
    {
        Visit.CheckAfterTurns();
    }
    Text += FOldGame::DescribeWorld();
    return Text;
}

// Original bug: City_Race_Can_Unlock_Building() looks up what "no building" requires, -1, in front of an array on the stack.
// If a 0 happens to be there, the production window does not show what a building allows. It depends on the compiler, so it is avoided here.
void AvoidGarbage()
{
    bldg_data_table[ToIndex(EBuilding::None)].reqd_bldg_1 = ToIndex(EBuilding::None);
    bldg_data_table[ToIndex(EBuilding::None)].reqd_bldg_2 = ToIndex(EBuilding::None);
}

void CheckVisits(const std::string & ExpectedName, const std::vector<FVisit> & Visits, const std::function<void()> & ShowWindow = City_Screen)
{
    FOldGame::StartNewWorld(Seed);
    AvoidGarbage();
    for(int Turn = 0; Turn < 3; Turn++)
    {
        FOldGame::PlayTurn();
    }
    ASSERT_EQ(static_cast<int>(_CITIES[Town].owner_idx), Person);
    FOldGame::TakeSnapshot();
    std::string Text;
    for(const FVisit & Visit : Visits)
    {
        // Not RestoreSnapshot(): turns also need the state of the computer players from the beginning.
        FOldGame::LoadSave("SNAPSHOT.GAM", Seed);
        Text += PlayVisit(Visit, ShowWindow);
    }
    CheckExpectedText(ExpectedName, Text);
}

} // namespace


TEST(FTownWindows, Farmers)
{
    SKIP_WITHOUT_OLD_GAME();
    CheckVisits("TownWindowsFarmers",
    {
        {"more", {Citizen(5), Escape}, {}, [] { EXPECT_EQ(GetFarmers(), 6); }},
        {"fewer", {Citizen(3), Escape}, [] { _CITIES[Town].farmer_count = 7; }, [] { EXPECT_EQ(GetFarmers(), 4); }},
        {"fewer than needed", {Citizen(0), Escape}, [] { _CITIES[Town].farmer_count = 7; }, [] { EXPECT_EQ(GetFarmers(), 3); }},
    });
}


TEST(FTownWindows, FarmersAndRebels)
{
    SKIP_WITHOUT_OLD_GAME();
    CheckVisits("TownWindowsRebels",
    {
        {"everybody who is no rebel", {Citizen(5), Escape}, MakeRebels, [] { EXPECT_EQ(CountRebels(), 2); EXPECT_EQ(GetFarmers(), 6); }},
        {"a click on a rebel", {Citizen(6), Escape}, MakeRebels, [] { EXPECT_EQ(CountRebels(), 2); EXPECT_EQ(GetFarmers(), 4); }},
        // The old code makes farmers of the rebels first, and takes the rebels out of them afterwards.
        {"more farmers than there can be", {Citizen(3), Escape}, [] { MakeRebels(); _CITIES[Town].farmer_count = 7; },
            [] { EXPECT_EQ(CountRebels(), 2); EXPECT_EQ(GetFarmers(), 4); }},
    });
}


TEST(FTownWindows, Buying)
{
    SKIP_WITHOUT_OLD_GAME();
    CheckVisits("TownWindowsBuying",
    {
        {"no", {Buy, No, Escape}, {}, [] { EXPECT_EQ(GetGold(), 3000); }},
        {"yes", {Buy, Yes, Escape}, {}, [] { EXPECT_EQ(GetGold(), 3000 - 240); EXPECT_EQ(GetProduction(), 60); }},
        {"yes, with the mouse, less than half done", {BuyButton, Yes, Escape}, [] { _CITIES[Town].Prod_Accu = 10; }, [] { EXPECT_EQ(GetGold(), 3000 - 150); }},
        {"yes, more than half done", {Buy, Yes, Escape}, [] { _CITIES[Town].Prod_Accu = 30; }, [] { EXPECT_EQ(GetGold(), 3000 - 60); }},
        {"too little gold", {Buy, Yes, Escape}, [] { _players[Person].gold_reserve = 239; },
            [] { EXPECT_EQ(GetGold(), 239); EXPECT_EQ(GetProduction(), 0); }},
    });
}


TEST(FTownWindows, Selling)
{
    SKIP_WITHOUT_OLD_GAME();
    CheckVisits("TownWindowsSelling",
    {
        {"no", {Granary, No, Escape}, {}, [] { EXPECT_EQ(GetGold(), 3000); EXPECT_EQ(GetBuilding(EBuilding::Granary), bs_Built); }},
        {"yes, but only one each turn", {Granary, Yes, Barracks, Escape, Escape}, {},
            []
            {
                EXPECT_EQ(GetGold(), 3000 + 13);
                EXPECT_EQ(GetBuilding(EBuilding::Granary), bs_Removed);
                EXPECT_EQ(GetBuilding(EBuilding::Barracks), bs_Built);
                EXPECT_EQ(static_cast<int>(_CITIES[Town].sold_building), ST_TRUE);
            }},
        {"needed by another building", {Shrine, Escape, Escape}, [] { Build(EBuilding::Temple); },
            [] { EXPECT_EQ(GetGold(), 3000); EXPECT_EQ(GetBuilding(EBuilding::Shrine), bs_Built); }},
        {"needed by the product", {Barracks, Escape, Yes, Escape}, [] { _CITIES[Town].construction = ToIndex(EBuilding::Armory); },
            [] { EXPECT_EQ(GetGold(), 3000 + 10); EXPECT_EQ(GetProduct(), ToIndex(EBuilding::Housing)); }},
    });
}


// Also for a late message, which can open the window of a town of somebody else.
TEST(FTownWindows, BuyingWhatIsRare)
{
    SKIP_WITHOUT_OLD_GAME();
    CheckVisits("TownWindowsBuyingRare",
    {
        {"a unit", {Buy, Yes, Escape}, [] { SetQueue({FindUnitOfTown("Swordsmen"), ToIndex(EBuilding::Repeat)}); },
            [] { EXPECT_EQ(GetGold(), 3000 - 80); EXPECT_EQ(GetProduction(), 20); }},
        {"one turn left", {Buy, Yes, Escape}, [] { _CITIES[Town].Prod_Accu = 59; }, [] { EXPECT_EQ(GetGold(), 3000); EXPECT_EQ(GetProduction(), 59); }},
        {"all the gold there is", {Buy, Yes, Escape}, [] { _players[Person].gold_reserve = 240; }, [] { EXPECT_EQ(GetGold(), 0); EXPECT_EQ(GetProduction(), 60); }},
        {"trade goods", {Buy, Yes, Escape}, [] { SetQueue({ToIndex(EBuilding::TradeGoods)}); }, [] { EXPECT_EQ(GetGold(), 3000); }},
        {"the town of another wizard", {Buy, Yes, Escape}, [] { _CITIES[Town].owner_idx = 1; }, [] { EXPECT_LT(GetGold(), 3000); EXPECT_GE(GetProduction(), 60); }},
    });
}


TEST(FTownWindows, SellingWhatIsRare)
{
    SKIP_WITHOUT_OLD_GAME();
    constexpr FInput Walls{0, 100, 190};
    constexpr FInput Sawmill{0, 121, 167};
    constexpr FInput Temple{0, 175, 126};
    CheckVisits("TownWindowsSellingRare",
    {
        {"city walls", {Walls, Yes, Escape}, [] { Build(EBuilding::CityWalls); }, [] { EXPECT_EQ(GetBuilding(EBuilding::CityWalls), bs_Removed); }},
        {"needed by the unit", {Barracks, Escape, Yes, Escape}, [] { SetQueue({FindUnitOfTown("Swordsmen"), ToIndex(EBuilding::Repeat)}); },
            [] { EXPECT_EQ(GetGold(), 3000 + 10); EXPECT_EQ(GetProduct(), ToIndex(EBuilding::TradeGoods)); }},
        {"a sawmill, while the town makes trade goods", {Sawmill, Yes, Escape}, [] { Build(EBuilding::Sawmill); SetQueue({ToIndex(EBuilding::TradeGoods)}); },
            [] { EXPECT_EQ(GetBuilding(EBuilding::Sawmill), bs_Removed); EXPECT_EQ(GetProduct(), ToIndex(EBuilding::TradeGoods)); }},
        {"needed by the product, under the grand vizier", {Barracks, Escape, Yes, Escape},
            [] { grand_vizier = ST_TRUE; SetQueue({ToIndex(EBuilding::Armory), ToIndex(EBuilding::Library), ToIndex(EBuilding::Housing)}); },
            [] { EXPECT_EQ(GetGold(), 3000 + 10); EXPECT_EQ(GetProduct(), ToIndex(EBuilding::Library)); }},
        {"one that has replaced another", {Temple, Yes, Escape}, [] { Build(EBuilding::Temple); SetBuilding(EBuilding::Shrine, bs_Replaced); },
            [] { EXPECT_EQ(GetBuilding(EBuilding::Temple), bs_Removed); EXPECT_EQ(GetBuilding(EBuilding::Shrine), bs_Replaced); },
            1, [] { EXPECT_EQ(GetBuilding(EBuilding::Shrine), bs_Built); }},
        {"one that is gone already", {Granary, Escape}, [] { SetBuilding(EBuilding::Granary, bs_Removed); }, [] { EXPECT_EQ(GetGold(), 3000); }},
        // One that was sold and finished again in the same turn: it still stands in the picture.
        {"building status 3", {Granary, Yes, Escape}, [] { SetBuilding(EBuilding::Granary, 3); },
            [] { EXPECT_EQ(GetGold(), 3000 + 13); EXPECT_EQ(GetBuilding(EBuilding::Granary), bs_Removed); }},
        {"building status 3, needed by another", {Shrine, Escape, Escape}, [] { Build(EBuilding::Temple); SetBuilding(EBuilding::Shrine, 3); },
            [] { EXPECT_EQ(GetGold(), 3000); EXPECT_EQ(GetBuilding(EBuilding::Shrine), 3); }},
        {"the town of another wizard, needed by the product", {Barracks, Escape, Yes, Escape},
            [] { _CITIES[Town].owner_idx = 1; SetQueue({ToIndex(EBuilding::Armory), ToIndex(EBuilding::Housing)}); },
            [] { EXPECT_EQ(GetGold(), 3000); EXPECT_EQ(GetBuilding(EBuilding::Barracks), bs_Removed); EXPECT_EQ(GetProduct(), ToIndex(EBuilding::Housing)); }},
        {"an independent town", {Granary, Yes, Escape}, [] { _CITIES[Town].owner_idx = NEUTRAL_PLAYER_IDX; },
            [] { EXPECT_EQ(GetGold(), 3000); EXPECT_EQ(GetBuilding(EBuilding::Granary), bs_Removed); }},
    });
}


// Without the shrine there is one more rebel, and too few people for all the farmers. The town is calculated once, a second time gives other numbers.
TEST(FTownWindows, RebelsAfterSelling)
{
    SKIP_WITHOUT_OLD_GAME();
    CheckVisits("TownWindowsSellingRebels",
    {
        {"a shrine", {Shrine, Yes, Escape}, [] { MakeRebels(); _CITIES[Town].farmer_count = 6; },
            [] { EXPECT_EQ(GetBuilding(EBuilding::Shrine), bs_Removed); EXPECT_EQ(GetFarmers(), 5); EXPECT_EQ(CountRebels(), 3); }},
    });
}


TEST(FTownWindows, ChoosingBuildings)
{
    SKIP_WITHOUT_OLD_GAME();
    CheckVisits("TownWindowsChoosingBuildings",
    {
        {"a building instead of another", {Change, InList(5), InQueue(0), Ok, Escape}, {},
            [] { EXPECT_EQ(GetQueue(), MakeQueue({EBuilding::Temple, EBuilding::Housing})); EXPECT_EQ(GetProduct(), ToIndex(EBuilding::Temple)); }},
        {"trade goods", {Change, InQueue(0), InQueue(0), Ok, Escape}, {},
            [] { EXPECT_EQ(GetQueue(), MakeQueue({EBuilding::TradeGoods})); EXPECT_EQ(GetProduct(), ToIndex(EBuilding::TradeGoods)); }},
        {"several, and one out again", {Change, InList(5), InList(1), InList(5), InQueue(2), Ok, Escape}, {},
            [] { EXPECT_EQ(GetQueue(), MakeQueue({EBuilding::Library, EBuilding::Temple, EBuilding::Parthenon, EBuilding::Housing})); }},
        {"out with a building that others need", {Change, InList(4), InList(0), InQueue(0), Ok, Escape}, {},
            [] { EXPECT_EQ(GetQueue(), MakeQueue({EBuilding::Armory, EBuilding::Housing})); }},
        {"cancelled", {Change, InList(5), InQueue(0), Cancel, Escape}, {},
            [] { EXPECT_EQ(GetQueue(), MakeQueue({EBuilding::Library, EBuilding::Housing})); EXPECT_EQ(GetProduct(), ToIndex(EBuilding::Library)); }},
    });
}


TEST(FTownWindows, ChoosingUnits)
{
    SKIP_WITHOUT_OLD_GAME();
    CheckVisits("TownWindowsChoosingUnits",
    {
        {"a unit, over and over", {Change, InQueue(0), ShowUnits, InList(1), InQueue(1), Ok, Escape}, {},
            [] { EXPECT_EQ(GetQueue().size(), 2u); EXPECT_GE(GetProduct(), ToIndex(EBuilding::FirstUnit)); EXPECT_EQ(GetQueue().back(), ToIndex(EBuilding::Repeat)); }},
        {"until the queue is full", {Change, InList(0), InList(1), InList(0), InList(1), InList(0), InList(1),
            InList(0), InList(1), InList(0), InList(1), InList(0), InList(1), Escape, Ok, Escape}, {},
            [] { EXPECT_EQ(GetQueue().size(), 13u); EXPECT_EQ(GetProduct(), ToIndex(EBuilding::Library)); }},
    });
}


TEST(FTownWindows, TurnAfterwards)
{
    SKIP_WITHOUT_OLD_GAME();
    CheckVisits("TownWindowsTurns",
    {
        {"bought", {Buy, Yes, Escape}, {}, [] { EXPECT_EQ(GetGold(), 3000 - 240); },
            2, [] { EXPECT_EQ(GetBuilding(EBuilding::Library), bs_Built); EXPECT_EQ(GetProduct(), ToIndex(EBuilding::Housing)); }},
        {"a queue", {Change, InList(5), InList(0), Ok, Escape}, [] { _CITIES[Town].Prod_Accu = 58; },
            [] { EXPECT_EQ(GetQueue(), MakeQueue({EBuilding::Library, EBuilding::Temple, EBuilding::Armory, EBuilding::Housing})); },
            2, [] { EXPECT_EQ(GetBuilding(EBuilding::Library), bs_Built); EXPECT_EQ(GetProduct(), ToIndex(EBuilding::Temple)); }},
        // The town has food for one more unit only.
        {"units, over and over", {Change, InQueue(0), ShowUnits, InList(0), InQueue(1), Ok, Escape}, {},
            [] { EXPECT_EQ(GetQueue().back(), ToIndex(EBuilding::Repeat)); },
            3, [] { EXPECT_EQ(GetQueue().back(), ToIndex(EBuilding::Repeat)); EXPECT_EQ(CountUnits(), 3); }},
        {"sold", {Granary, Yes, Escape}, {}, [] { EXPECT_EQ(GetGold(), 3000 + 13); },
            1, [] { EXPECT_NE(GetBuilding(EBuilding::Granary), bs_Built); EXPECT_EQ(static_cast<int>(_CITIES[Town].sold_building), ST_FALSE); }},
    });
}


TEST(FTownWindows, Enchantments)
{
    SKIP_WITHOUT_OLD_GAME();
    constexpr FInput First{0, 150, 54};
    constexpr FInput Second{0, 150, 61};
    const auto Prepare = []
    {
        Enchant(Town, ECityEnchantment::Famine, 1);
        Enchant(Town, ECityEnchantment::Prosperity, Person);
    };
    CheckVisits("TownWindowsEnchantments",
    {
        {"no", {Second, No, Escape}, Prepare, [] { EXPECT_EQ(GetEnchantment(Town, ECityEnchantment::Prosperity), 1); }},
        {"yes", {Second, Yes, Escape}, Prepare, [] { EXPECT_EQ(GetEnchantment(Town, ECityEnchantment::Prosperity), 0); }},
        // Original bug: whose it is does not matter, only whose town.
        {"of somebody else", {First, Yes, Escape}, Prepare, [] { EXPECT_EQ(GetEnchantment(Town, ECityEnchantment::Famine), 0); }},
    });
}


TEST(FTownWindows, Resources)
{
    SKIP_WITHOUT_OLD_GAME();
    CheckVisits("TownWindowsResources",
    {
        {"food", {Resource(0), Escape, Escape}, {}, {}},
        {"production", {Resource(1), Escape, Escape}, {}, {}},
        // Bug of the old code: drawing adds the field a second time, so the click finds nothing.
        {"upkeep, which does not open", {Resource(2), Escape}, {}, {}},
        {"gold", {{0, 60, 72}, Escape, Escape}, {}, {}},
        {"power", {Resource(3), Escape, Escape}, {}, {}},
    });
}


TEST(FTownWindows, Research)
{
    SKIP_WITHOUT_OLD_GAME();
    CheckVisits("TownWindowsResearch",
    {
        {"research", {Resource(4), Escape, Escape}, [] { Build(EBuilding::Library); _CITIES[Town].construction = ToIndex(EBuilding::Housing); }, {}},
    });
}


TEST(FTownWindows, FullGarrison)
{
    SKIP_WITHOUT_OLD_GAME();
    CheckVisits("TownWindowsFullGarrison",
    {
        // InList(5) is a building, so it is still possible.
        {"a unit refused", {Change, ShowUnits, InList(0), Escape, ShowUnits, InList(5), Ok, Escape}, FillGarrison,
            [] { EXPECT_EQ(GetQueue(), MakeQueue({EBuilding::Library, EBuilding::Temple, EBuilding::Housing})); }},
    });
}


TEST(FTownWindows, ImpossibleQueue)
{
    SKIP_WITHOUT_OLD_GAME();
    // Only the Library is possible: what the Wizards' Guild and the Parthenon need is missing, and the Granary is built already.
    const auto Prepare = []
    {
        SetQueue({ToIndex(EBuilding::WizardsGuild), ToIndex(EBuilding::Parthenon), ToIndex(EBuilding::Library), ToIndex(EBuilding::Granary), ToIndex(EBuilding::Housing)});
    };
    const auto PrepareUnit = []
    {
        SetQueue({ToIndex(EBuilding::Library), ToProduct(EUnitType::Warship), ToIndex(EBuilding::Repeat)});
    };
    CheckVisits("TownWindowsImpossible",
    {
        {"ok", {Change, Ok, Escape}, Prepare,
            [] { EXPECT_EQ(GetQueue(), MakeQueue({EBuilding::Library, EBuilding::Housing})); EXPECT_EQ(GetProduct(), ToIndex(EBuilding::Library)); }},
        {"cancelled, so the town still has it", {Change, Cancel, Escape}, Prepare,
            [] { EXPECT_EQ(GetQueue().size(), 5u); EXPECT_EQ(GetProduct(), ToIndex(EBuilding::WizardsGuild)); }},
        {"a unit that was to be repeated, ok", {Change, Ok, Escape}, PrepareUnit,
            [] { EXPECT_EQ(GetQueue(), MakeQueue({EBuilding::Library, EBuilding::TradeGoods})); }},
        {"a unit that was to be repeated, cancelled", {Change, Cancel, Escape}, PrepareUnit,
            [] { EXPECT_EQ(GetQueue().size(), 3u); EXPECT_EQ(GetQueue().back(), ToIndex(EBuilding::Repeat)); }},
    });
}


namespace
{

// The window of the town would look up the name of "nothing chosen", so only the production window is opened.
void CheckVisitsWithoutQueue(const std::string & ExpectedName, bool bHasVizier)
{
    const auto WithProduct = [bHasVizier](int Product)
    {
        grand_vizier = bHasVizier ? ST_TRUE : ST_FALSE;
        LeaveWithoutQueue(Product);
    };
    CheckVisits(ExpectedName,
    {
        {"a building", {Ok}, [=] { WithProduct(ToIndex(EBuilding::Library)); },
            [] { EXPECT_EQ(GetQueue(), MakeQueue({EBuilding::Library, EBuilding::Housing})); }},
        {"a building, cancelled", {Cancel}, [=] { WithProduct(ToIndex(EBuilding::Library)); },
            [] { EXPECT_EQ(GetQueue(), MakeQueue({EBuilding::Library, EBuilding::Housing})); }},
        {"a unit", {Ok}, [=] { WithProduct(GetSpearmen()); },
            [=] { EXPECT_EQ(GetQueue(), (std::vector<int>{GetSpearmen(), ToIndex(bHasVizier ? EBuilding::Housing : EBuilding::Repeat)})); }},
        {"trade goods", {Ok}, [=] { WithProduct(ToIndex(EBuilding::TradeGoods)); }, [] { EXPECT_EQ(GetQueue(), MakeQueue({EBuilding::TradeGoods})); }},
        {"nothing chosen", {Ok}, [=] { WithProduct(ToIndex(EBuilding::Auto)); },
            [] { EXPECT_EQ(GetQueue(), MakeQueue({EBuilding::Housing})); EXPECT_EQ(GetProduct(), ToIndex(EBuilding::Housing)); }},
        {"nothing chosen, cancelled", {Cancel}, [=] { WithProduct(ToIndex(EBuilding::Auto)); },
            [] { EXPECT_EQ(GetQueue(), MakeQueue({EBuilding::Housing})); EXPECT_EQ(GetProduct(), ToIndex(EBuilding::Auto)); }},
    },
    []
    {
        Set_Page_On();
        Fill(0, 0, 319, 199, 0);
        Production_Screen();
    });
}

void CheckLastEntry(const std::string & ExpectedName, bool bHasVizier)
{
    const auto Prepare = [bHasVizier]
    {
        grand_vizier = bHasVizier ? ST_TRUE : ST_FALSE;
        SetQueue({GetSpearmen(), ToIndex(EBuilding::Repeat)});
    };
    const auto ExpectLast = [](EBuilding Last) { return [Last] { EXPECT_EQ(GetQueue(), (std::vector<int>{GetSpearmen(), ToIndex(Last)})); }; };
    CheckVisits(ExpectedName,
    {
        {"changed once", {Change, InQueue(1), Ok, Escape}, Prepare, ExpectLast(EBuilding::TradeGoods)},
        {"changed twice", {Change, InQueue(1), InQueue(1), Ok, Escape}, Prepare, ExpectLast(EBuilding::Housing)},
        {"changed three times", {Change, InQueue(1), InQueue(1), InQueue(1), Ok, Escape}, Prepare, ExpectLast(EBuilding::Repeat)},
        {"without the unit", {Change, InQueue(0), Ok, Escape}, Prepare, [] { EXPECT_EQ(GetQueue(), MakeQueue({EBuilding::TradeGoods})); }},
    });
}

} // namespace


TEST(FTownWindows, WithoutQueue)
{
    SKIP_WITHOUT_OLD_GAME();
    CheckVisitsWithoutQueue("TownWindowsWithoutQueue", false);
}


TEST(FTownWindows, WithoutQueueUnderVizier)
{
    SKIP_WITHOUT_OLD_GAME();
    CheckVisitsWithoutQueue("TownWindowsWithoutQueueVizier", true);
}


TEST(FTownWindows, LastEntry)
{
    SKIP_WITHOUT_OLD_GAME();
    CheckLastEntry("TownWindowsLastEntry", false);
}


TEST(FTownWindows, LastEntryUnderVizier)
{
    SKIP_WITHOUT_OLD_GAME();
    CheckLastEntry("TownWindowsLastEntryVizier", true);
}


TEST(FTownWindows, Outposts)
{
    SKIP_WITHOUT_OLD_GAME();
    const auto Prepare = []
    {
        _CITIES[Town].size = 0;
        _CITIES[Town].population = 0;
        _CITIES[Town].farmer_count = 0;
        _CITIES[Town].Pop_10s = 5;
        Enchant(Town, ECityEnchantment::NaturesEye, Person);
    };
    CheckVisits("TownWindowsOutposts",
    {
        {"closed", {Escape}, Prepare, {}},
        // The old code asks, but does nothing.
        {"an enchantment not turned off", {{0, 150, 107}, Yes, Escape}, Prepare,
            [] { EXPECT_EQ(GetEnchantment(Town, ECityEnchantment::NaturesEye), 1); }},
    }, [] { Outpost_Screen(ST_FALSE); });
}


TEST(FTownWindows, EnemyTowns)
{
    SKIP_WITHOUT_OLD_GAME();
    CheckVisits("TownWindowsEnemies",
    {
        // Original bug: an enchantment belongs to the owner of the town, so the person is not asked.
        {"a click on an enchantment of the person", {{0, 210, 54}, Escape}, [] { Enchant(1, ECityEnchantment::Famine, Person); },
            [] { EXPECT_EQ(GetEnchantment(1, ECityEnchantment::Famine), 1); }},
    },
    []
    {
        _city_idx = 1;
        Set_Square_Explored_Flags_Range(_CITIES[1].wx, _CITIES[1].wy, _CITIES[1].wp, 1);
        Set_Square_Scouted(_CITIES[1].wx, _CITIES[1].wy, _CITIES[1].wp);
        Enemy_City_Screen();
    });
}


TEST(FTownWindows, EnemyTownOutOfSightTellsNothing)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(4711);
    _city_idx = 1;
    ASSERT_EQ(Check_Square_Scouted(_CITIES[1].wx, _CITIES[1].wy, _CITIES[1].wp), ST_FALSE);
    const auto Show = [] { return FOldGame::UseWindows([] { Enemy_City_Screen(); }, {Escape}); };
    const std::string Before = Show();
    _CITIES[1].population = static_cast<int8_t>(_CITIES[1].population + 3);
    _CITIES[1].bldg_status[ToIndex(EBuilding::Granary)] = bs_Built;
    Enchant(1, ECityEnchantment::Famine, Person);
    EXPECT_EQ(Show(), Before);
}


// A person sees a town, leaves, and the town changes, is saved, loaded, and destroyed.
TEST(FTownWindows, TownOutOfSightLooksAsItWasSeenLast)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(4711);
    const int16_t wx = _CITIES[1].wx;
    const int16_t wy = _CITIES[1].wy;
    const int16_t wp = _CITIES[1].wp;
    const auto IsOnMap = [&]
    {
        const std::vector<FTownOnMap> Towns = Get_Towns_On_Map(wp);
        return std::ranges::any_of(Towns, [&](const FTownOnMap & Town) { return (Town.wx == wx) && (Town.wy == wy); });
    };
    EXPECT_FALSE(IsOnMap());
    Set_Square_Explored_Flags_Range(wx, wy, wp, 1);
    EXPECT_FALSE(IsOnMap());            // on explored land, but nobody has seen it

    Set_Square_Scouted(wx, wy, wp);
    Remember_What_Is_In_Sight();
    Update_Scouted_And_Contacted();     // his units are somewhere else
    ASSERT_NE(Find_Remembered_Town(wx, wy, wp), nullptr);
    EXPECT_TRUE(Find_Remembered_Town(wx, wy, wp)->Garrison.has_value());
    const auto Show = []
    {
        _city_idx = 1;
        return FOldGame::UseWindows([] { Enemy_City_Screen(); }, {Escape});
    };
    const std::string Before = Show();
    const int Population = Find_Remembered_Town(wx, wy, wp)->Town.Population;
    _CITIES[1].population = static_cast<int8_t>(Population + 3);
    _CITIES[1].bldg_status[ToIndex(EBuilding::Granary)] = bs_Built;
    Enchant(1, ECityEnchantment::Famine, Person);
    EXPECT_EQ(Show(), Before);
    EXPECT_EQ(_city_idx, 1);
    EXPECT_EQ(_CITIES[1].population, Population + 3);

    Save_SAVE_GAM(7);
    Save_People(7);
    Get_Town_Memory() = {};
    Load_SAVE_GAM(7);
    Load_People(7);
    Loaded_Game_Update();
    ASSERT_NE(Find_Remembered_Town(wx, wy, wp), nullptr);
    EXPECT_EQ(Show(), Before);

    Destroy_City(1);
    EXPECT_TRUE(IsOnMap());
    Set_Square_Scouted(wx, wy, wp);
    Remember_What_Is_In_Sight();
    EXPECT_FALSE(IsOnMap());
}


// A save game from before the memory
TEST(FTownWindows, SaveWithoutMemoryRemembersExploredTowns)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(4711);
    Set_Square_Explored_Flags_Range(_CITIES[1].wx, _CITIES[1].wy, _CITIES[1].wp, 1);
    Save_SAVE_GAM(6);
    FOldGame::StartNewWorld(99);
    Load_SAVE_GAM(6);
    Load_People(6);
    Loaded_Game_Update();
    const FSeenTown * Seen = Find_Remembered_Town(_CITIES[1].wx, _CITIES[1].wy, _CITIES[1].wp);
    ASSERT_NE(Seen, nullptr);
    EXPECT_EQ(Seen->Town.Name, _CITIES[1].name.AsOldText());
    EXPECT_FALSE(Seen->Garrison.has_value());
}


TEST(FTownWindows, List)
{
    SKIP_WITHOUT_OLD_GAME();
    // More towns than rows
    const auto Prepare = []
    {
        for(int Slot = 0; Slot < _cities; Slot++)
        {
            _CITIES[Slot].owner_idx = Person;
        }
    };
    CheckVisits("TownWindowsList",
    {
        {"down and up", {{'D'}, {'U'}, Escape}, Prepare, [] { EXPECT_EQ(_city_idx, Town); }},
        {"a town opened", {{'D'}, {0, 60, 58}, Escape}, Prepare, [] { EXPECT_EQ(_city_idx, 3); }},
    },
    []
    {
        current_screen = scr_Cities_Screen;
        CityList_Screen();
        if(current_screen == scr_City_Screen)
        {
            City_Screen();
        }
    });
}


namespace
{

constexpr int Finished = ToIndex(EBuilding::Granary);
constexpr int Other = 1;
constexpr int MostMessages = 20;

// As a turn leaves them. A town that can no longer produce something has the negative number of the product.
void SetMessages(const std::vector<std::pair<int, int>> & Messages)
{
    g_bldg_msg_ctr = static_cast<int8_t>(Messages.size());
    for(size_t Index = 0; Index < Messages.size(); Index++)
    {
        MSG_Building_Complete[Index].city_idx = static_cast<int8_t>(Messages[Index].first);
        MSG_Building_Complete[Index].bldg_type_idx = static_cast<int16_t>(Messages[Index].second);
    }
}

} // namespace


// What Next_Turn_Proc() shows after a turn. The window of the town opens only when it needs a person.
TEST(FTownWindows, MessagesAfterTheTurn)
{
    SKIP_WITHOUT_OLD_GAME();
    constexpr FInput Close = Escape;
    CheckVisits("TownWindowsMessages",
    {
        {"none", {}, [] { SetMessages({}); }, {}},
        {"finished, and the queue goes on", {Close},
            [] { SetQueue({ToIndex(EBuilding::Library), ToIndex(EBuilding::Housing)}); SetMessages({{Town, Finished}}); },
            [] { EXPECT_EQ(GetProduct(), ToIndex(EBuilding::Library)); }},
        {"finished, and nothing is left", {Close, Escape}, [] { SetQueue({ToIndex(EBuilding::Housing)}); SetMessages({{Town, Finished}}); }, {}},
        {"can no longer produce a building", {Close, Escape},
            []
            {
                SetBuilding(EBuilding::Barracks, bs_Removed);
                SetQueue({ToIndex(EBuilding::Armory), ToIndex(EBuilding::Library), ToIndex(EBuilding::Housing)});
                SetMessages({{Town, -ToIndex(EBuilding::Armory)}});
            },
            [] { EXPECT_EQ(GetQueue(), MakeQueue({EBuilding::Library, EBuilding::Housing})); EXPECT_EQ(GetProduct(), ToIndex(EBuilding::Library)); }},
        {"can no longer produce a unit", {Close, Escape},
            []
            {
                SetBuilding(EBuilding::Barracks, bs_Removed);
                SetQueue({FindUnitOfTown("Swordsmen"), ToIndex(EBuilding::Repeat)});
                SetMessages({{Town, -GetProduct()}});
            },
            [] { EXPECT_EQ(GetProduct(), ToIndex(EBuilding::TradeGoods)); }},
        {"can no longer produce, and nothing is chosen", {Escape},
            [] { LeaveWithoutQueue(ToIndex(EBuilding::Auto)); SetMessages({{Town, -ToIndex(EBuilding::Armory)}}); },
            [] { EXPECT_EQ(GetProduct(), ToIndex(EBuilding::Housing)); }},
        {"two towns", {Close, Escape, Close, Escape},
            []
            {
                SetQueue({ToIndex(EBuilding::Housing)});
                _CITIES[Other].owner_idx = Person;
                _CITIES[Other].construction = ToIndex(EBuilding::Housing);
                SetMessages({{Town, Finished}, {Other, ToIndex(EBuilding::Smithy)}});
            },
            [] { EXPECT_EQ(_city_idx, Other); }},
        // There is room for 20. The town with the next one drops at once what it can not produce.
        {"more than 20", std::vector<FInput>(MostMessages, Close),
            []
            {
                SetMessages(std::vector<std::pair<int, int>>(MostMessages, {Town, Finished}));
                SetBuilding(EBuilding::Barracks, bs_Removed);
                SetQueue({ToIndex(EBuilding::Armory), ToIndex(EBuilding::Library), ToIndex(EBuilding::Housing)});
                City_Cancel_Production(Town);
                EXPECT_EQ(static_cast<int>(g_bldg_msg_ctr), MostMessages);
            },
            [] { EXPECT_EQ(GetQueue(), MakeQueue({EBuilding::Library, EBuilding::Housing})); }},
        // When a town is destroyed, City_Delete_Building_Complete_Messages() can leave a number that is too high.
        {"the town behind the last one", {Close, Escape},
            [] { _CITIES[_cities - 1].construction = ToIndex(EBuilding::Housing); SetMessages({{_cities, Finished}}); },
            [] { EXPECT_EQ(_city_idx, _cities - 1); }},
        {"an outpost", {Close, Escape},
            []
            {
                _CITIES[Town].size = 0;
                _CITIES[Town].population = 0;
                _CITIES[Town].farmer_count = 0;
                SetQueue({ToIndex(EBuilding::Housing)});
                SetMessages({{Town, Finished}});
            }, {}},
    }, Show_Town_Messages);
}
