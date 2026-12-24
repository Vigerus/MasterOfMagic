// What a person does in the window of a town: every picture, and the town and the world afterwards, as the old code had it.

#include <cstdint>
#include <functional>
#include <sstream>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "Buildings.h"
#include "OldGameBridge.h"
#include "TownDefs.h"

#include "MOM_DAT.h"
#include "MOX_DAT.h"
#include "MOX_DEF.h"
#include "Fonts.h"
#include "Mouse.h"
#include "STU_GARB.h"
#include "random.h"

#include "CITYCALC.h"
#include "CityScr.h"
#include "MainScr_Maps.h"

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
    std::function<void()> CheckAfterTurns;
};

int CountRebels()
{
    return City_Rebel_Count(Town);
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

void Build(EBuilding Building)
{
    _CITIES[Town].bldg_status[ToIndex(Building)] = bs_Built;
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

std::string DescribeTown()
{
    const s_CITY & City = _CITIES[Town];
    std::ostringstream Text;
    Text << "town " << static_cast<const char *>(City.name) << " owner " << static_cast<int>(City.owner_idx)
        << " population " << static_cast<int>(City.population) << " farmers " << static_cast<int>(City.farmer_count)
        << " sold " << static_cast<int>(City.sold_building) << " gold " << GetGold() << " units " << CountUnits() << "\n";
    Text << "product " << GetProduct() << " production " << static_cast<int>(City.Prod_Accu) << " queue";
    for(const int Product : GetQueue())
    {
        Text << " " << Product;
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

std::string PlayVisit(const FVisit & Visit)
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
    Text += FOldGame::UseWindows(City_Screen, Visit.Inputs, FramesPerInput);
    Text += DescribeTown();
    Visit.Check();
    for(int Turn = 0; Turn < Visit.TurnCount; Turn++)
    {
        FOldGame::PlayTurn();
        Text += "turn\n" + DescribeTown();
    }
    if(Visit.CheckAfterTurns)
    {
        Visit.CheckAfterTurns();
    }
    Text += FOldGame::DescribeWorld();
    return Text;
}

void CheckVisits(const std::string & ExpectedName, const std::vector<FVisit> & Visits)
{
    FOldGame::StartNewWorld(Seed);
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
        Text += PlayVisit(Visit);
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
