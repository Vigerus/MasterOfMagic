// The module Towns and the windows onto it: _CITIES, _city_queues, _FORTRESSES and the capital_race in _players.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "Buildings.h"
#include "CityEnchantments.h"
#include "GameActions.h"
#include "GameDefs.h"
#include "GameIds.h"
#include "ISession.h"
#include "ITowns.h"
#include "MapPosition.h"
#include "OldGameBridge.h"
#include "OldGameBridgeHelpers.h"
#include "OldGameTowns.h"
#include "OldGameUnits.h"
#include "OverlandEnchantmentSet.h"
#include "Races.h"
#include "TownData.h"
#include "TownDefs.h"
#include "UnitTypes.h"
#include "WorldDefs.h"

#include "MOM_DAT.h"
#include "MOX_DAT.h"
#include "MOX_DEF.h"
#include "random.h"

#include "AdvsrScr.h"
#include "CITYCALC.h"
#include "City_ovr55.h"
#include "EVENTS.h"
#include "NEXTTURN.h"

#include "Support/OldGame.h"

namespace
{

constexpr uint32_t Seed = 777;
constexpr int16_t Person = 0;
constexpr int Slot = 2;

ITowns & Module()
{
    return OldGameBridge::GetSession().GetTowns();
}

FTown LookAt(int OfSlot)
{
    const FTown * Town = Module().Find(OldGameBridge::ToTownId(OfSlot));
    EXPECT_NE(Town, nullptr) << "slot " << OfSlot;
    return (Town != nullptr) ? *Town : FTown();
}

std::vector<uint8_t> CopyBytes(const s_CITY & City)
{
    std::vector<uint8_t> Bytes(sizeof(s_CITY));
    std::memcpy(Bytes.data(), static_cast<const void *>(&City), Bytes.size());
    return Bytes;
}

// The window of the module, as RefreshTowns() has to leave it.
void Refresh()
{
    OldGameBridge::RefreshTowns();
    EXPECT_TRUE(OldGameBridge::AreTownsInStep());
}

void Start()
{
    FOldGame::StartNewWorld(Seed);
    ASSERT_GT(static_cast<int>(_cities), Slot + 3);
    ASSERT_TRUE(OldGameBridge::AreTownsInStep());
}

void FillSlotBehindTheLast()
{
    _CITIES[_cities] = _CITIES[Slot];
    _CITIES[_cities].wx = 1;
    _CITIES[_cities].wy = 1;
    _city_queues[_cities].count = 0;
}

} // namespace


TEST(FOldGameTowns, EveryKindOfFieldReachesTheModule)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(Start());

    s_CITY & City = _CITIES[Slot];
    const auto Check = [](const std::string & What, const std::function<void()> & Write, const std::function<bool(const FTown &)> & IsThere)
    {
        EXPECT_FALSE(IsThere(LookAt(Slot))) << What;
        Write();
        EXPECT_TRUE(IsThere(LookAt(Slot))) << What;
        EXPECT_TRUE(OldGameBridge::AreTownsInStep()) << What;
    };
    Check("name", [&] { City.name.Set("Rivendell"); }, [](const FTown & Town) { return Town.Name == "Rivendell"; });
    Check("race", [&] { City.race = ToIndex(ERace::Troll); }, [](const FTown & Town) { return Town.Race == ERace::Troll; });
    Check("place", [&] { City.wx = 3; City.wy = 4; City.wp = 1; },
        [](const FTown & Town) { return Town.Position == FMapPosition{{3, 4}, EPlane::Myrror}; });
    Check("owner", [&] { City.owner_idx = 3; }, [](const FTown & Town) { return Town.Owner == OldGameBridge::ToWizardId(3); });
    Check("population", [&] { City.population = 21; }, [](const FTown & Town) { return Town.Population == 21; });
    Check("growth", [&] { City.Pop_10s += 57; }, [](const FTown & Town) { return Town.Growth >= 57; });
    Check("size", [&] { City.size = 5; }, [](const FTown & Town) { return Town.Size == 5; });
    Check("farmers", [&] { City.farmer_count = 19; }, [](const FTown & Town) { return Town.Farmers == 19; });
    Check("building", [&] { City.bldg_status[ToIndex(EBuilding::Bank)] = bs_Built; }, [](const FTown & Town) { return Town.Has(EBuilding::Bank); });
    Check("number of buildings", [&] { City.bldg_cnt = 33; }, [](const FTown & Town) { return Town.BuildingCount == 33; });
    City.sold_building = ST_FALSE;
    Check("sold", [&] { City.sold_building = ST_TRUE; }, [](const FTown & Town) { return Town.bHasSoldBuilding; });
    Check("enchantment", [&] { City.enchantments[ToIndex(ECityEnchantment::Famine)] = 2; },
        [](const FTown & Town) { return Town.Enchantments[static_cast<size_t>(ToIndex(ECityEnchantment::Famine))] == OldGameBridge::ToWizardId(1); });
    Check("nightshade", [&] { City.enchantments[ToIndex(ECityEnchantment::Nightshade)] = 7; }, [](const FTown & Town) { return Town.NightshadeCount == 7; });
    Check("product", [&] { City.construction = ToIndex(EBuilding::Library); },
        [](const FTown & Town) { return Town.Product == FProduct::Make(EBuilding::Library); });
    Check("production", [&] { City.Prod_Accu = 321; }, [](const FTown & Town) { return Town.Production == 321; });
    Check("output", [&]
        {
            City.food_units = 201;
            City.production_units = 202;
            City.gold_units = 203;
            City.building_maintenance = 204;
            City.research_units = 205;
            City.mana_units = 206;
        },
        [](const FTown & Town) { return Town.Output == FTownOutput{201, 202, 203, 204, 205, 206}; });
    Check("contacts", [&] { City.contacts = 0; City.contacts = 1 << 2; },
        [](const FTown & Town) { return Town.KnownBy == std::vector{OldGameBridge::ToWizardId(2)}; });
    Check("queue", [&]
        {
            _city_queues[Slot].products[0] = ToIndex(EBuilding::Library);
            _city_queues[Slot].products[1] = ToIndex(EBuilding::Bank);
            _city_queues[Slot].count = 2;
        },
        [](const FTown & Town) { return Town.Queue == std::vector{FProduct::Make(EBuilding::Library), FProduct::Make(EBuilding::Bank)}; });
    Check("product in the queue", [&] { _city_queues[Slot].products[1] = ToIndex(EBuilding::University); },
        [](const FTown & Town) { return Town.Queue.back() == FProduct::Make(EBuilding::University); });
}


TEST(FOldGameTowns, HalfFinishedValuesReachTheModule)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(Start());
    _CITIES[Slot].owner_idx = ST_UNDEFINED;
    _CITIES[Slot].size = 0;
    _CITIES[Slot].population = 0;
    _CITIES[Slot].farmer_count = 9;
    _CITIES[Slot].bldg_status[ToIndex(EBuilding::Bank)] = 3;
    _city_queues[Slot].count = 0;
    EXPECT_TRUE(OldGameBridge::AreTownsInStep());
    EXPECT_FALSE(LookAt(Slot).Owner.IsValid());
    EXPECT_EQ(LookAt(Slot).Farmers, 9);
}


TEST(FOldGameTowns, CopiesDoNotReachTheModule)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(Start());
    const std::vector<FTown> Before = OldGameBridge::ReadTowns();

    s_CITY Copy = _CITIES[Slot];
    Copy.population = 25;
    s_CITY_QUEUE Queue = _city_queues[Slot];
    Queue.count = 1;
    Queue.products[0] = ToIndex(EBuilding::Bank);
    s_FORTRESS Fortress = _FORTRESSES[1];
    Fortress.wx = 1;
    // Still being filled
    FillSlotBehindTheLast();
    EXPECT_EQ(Module().GetAll().size(), Before.size());
    for(size_t Index = 0; Index < Before.size(); Index++)
    {
        EXPECT_EQ(LookAt(static_cast<int>(Index)), Before[Index]);
    }
    EXPECT_TRUE(OldGameBridge::AreTownsInStep());
}


TEST(FOldGameTowns, NewTowns)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(Start());
    const std::vector<FCityId> Before = Module().GetAll();
    FillSlotBehindTheLast();
    OldGameBridge::AddTownSlot();
    const FCityId New = OldGameBridge::ToTownId(_cities - 1);
    EXPECT_TRUE(New.IsValid());
    EXPECT_EQ(std::count(Before.begin(), Before.end(), New), 0);
    EXPECT_EQ(Module().GetAll().back(), New);
    EXPECT_EQ(LookAt(_cities - 1).Position, (FMapPosition{{1, 1}, LookAt(Slot).Position.Plane}));
    EXPECT_TRUE(OldGameBridge::AreTownsInStep());

    _CITIES[_cities - 1].population = 12;
    EXPECT_EQ(LookAt(_cities - 1).Population, 12);
    EXPECT_FALSE(OldGameBridge::ToTownId(_cities).IsValid());
    EXPECT_FALSE(OldGameBridge::ToTownId(-1).IsValid());
}


TEST(FOldGameTowns, TheOthersKeepTheirIds)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(Start());
    std::vector<FCityId> Expected = Module().GetAll();
    events_table->Population_Boom_Status = 1;
    events_table->Population_Boom_Data = Slot;
    const FOverlandEnchantmentSet Enchantments;
    EXPECT_EQ(OldGameBridge::ReadTownInput(Enchantments).GrowingTown, OldGameBridge::ToTownId(Slot));

    const FCityId Gone = OldGameBridge::ToTownId(Slot);
    const std::string NextName = LookAt(Slot + 1).Name;
    Destroy_City(Slot);
    Expected.erase(Expected.begin() + Slot);
    EXPECT_EQ(Module().Find(Gone), nullptr);
    EXPECT_EQ(Module().GetAll(), Expected);
    EXPECT_EQ(OldGameBridge::ToTownId(Slot), Expected[Slot]);
    EXPECT_EQ(LookAt(Slot).Name, NextName);
    EXPECT_EQ(OldGameBridge::ReadTownInput(Enchantments).GrowingTown, Expected[Slot]);
    EXPECT_TRUE(OldGameBridge::AreTownsInStep());

    _CITIES[Slot].population = 17;
    EXPECT_EQ(Module().Find(Expected[Slot])->Population, 17);
    OldGameBridge::RemoveTownSlot(_cities - 1);
    EXPECT_FALSE(OldGameBridge::ToTownId(_cities).IsValid());
    EXPECT_TRUE(OldGameBridge::AreTownsInStep());

    // Not the ID of the one that was there
    FillSlotBehindTheLast();
    OldGameBridge::AddTownSlot();
    EXPECT_EQ(std::count(Expected.begin(), Expected.end(), OldGameBridge::ToTownId(_cities - 1)), 0);
    EXPECT_TRUE(OldGameBridge::AreTownsInStep());
}


TEST(FOldGameTowns, AFortressMoves)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(Start());
    const FWizardId Wizard = OldGameBridge::ToWizardId(3);
    const ERace Race = (_players[3].capital_race == ToIndex(ERace::Troll)) ? ERace::Orc : ERace::Troll;
    _FORTRESSES[3].wx = 7;
    _FORTRESSES[3].wy = 8;
    _FORTRESSES[3].wp = 1;
    EXPECT_EQ(Module().GetCapital(Wizard)->Position, (FMapPosition{{7, 8}, EPlane::Myrror}));
    EXPECT_TRUE(OldGameBridge::AreTownsInStep());
    _players[3].capital_race = ToIndex(Race);
    EXPECT_EQ(Module().GetCapital(Wizard)->Race, Race);
    EXPECT_TRUE(OldGameBridge::AreTownsInStep());
    _FORTRESSES[3].active = ST_FALSE;
    EXPECT_FALSE(Module().GetCapital(Wizard)->bHasFortress);
    EXPECT_TRUE(OldGameBridge::AreTownsInStep());
    // There is no wizard for this one.
    _FORTRESSES[NEUTRAL_PLAYER_IDX].wx = 7;
    EXPECT_TRUE(OldGameBridge::AreTownsInStep());
}


TEST(FOldGameTowns, TheGrandVizier)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(Start());
    const FWizardId Wizard = OldGameBridge::ToWizardId(Person);
    EXPECT_EQ(Module().GetLeader(Wizard), ETownLeader::Person);
    EXPECT_EQ(Module().GetLeader(OldGameBridge::ToWizardId(1)), ETownLeader::Computer);

    FOldGame::UseWindows(Grand_Vizier_Window, {FInput{'N'}});
    EXPECT_EQ(Module().GetLeader(Wizard), ETownLeader::Person);
    FOldGame::UseWindows(Grand_Vizier_Window, {FInput{'Y'}});
    EXPECT_EQ(grand_vizier, ST_TRUE);
    EXPECT_EQ(Module().GetLeader(Wizard), ETownLeader::PersonWithVizier);
    EXPECT_TRUE(OldGameBridge::AreTownsInStep());

    OldGameBridge::TakeOverGame();
    EXPECT_EQ(Module().GetLeader(Wizard), ETownLeader::PersonWithVizier);
    Grand_Vizier_Window();
    EXPECT_EQ(grand_vizier, ST_FALSE);
    EXPECT_EQ(Module().GetLeader(Wizard), ETownLeader::Person);
    EXPECT_TRUE(OldGameBridge::AreTownsInStep());
}


TEST(FOldGameTowns, TheWindowsFollowTheModule)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(Start());
    // What the module does not know
    const char Name[LEN_CITY_NAME] = {'A', 'b', '\0', 'x', 'y', 'z'};
    for(int Index = 0; Index < _cities; Index++)
    {
        s_CITY & City = _CITIES[Index];
        City.bldg_status[ToIndex(EBuilding::Bank)] = 3;
        City.sold_building = 77;
        City.contacts |= 0x80;
        City.name.SetBytes(Name);
        _city_queues[Index].count = 0;
        _city_queues[Index].products[5] = 99;
    }
    const std::vector<uint8_t> Unchanged = CopyBytes(_CITIES[0]);
    const std::vector<uint8_t> Changed = CopyBytes(_CITIES[Slot + 1]);
    OldGameBridge::RefreshTowns();
    EXPECT_EQ(CopyBytes(_CITIES[0]), Unchanged);

    const FCityId Moved = OldGameBridge::ToTownId(Slot + 1);
    Module().Destroy(OldGameBridge::ToTownId(Slot));
    Module().Destroy(OldGameBridge::ToTownId(_cities - 1));
    Module().SetPopulation(Moved, 23, 45);
    Module().AddKnownBy(Moved, OldGameBridge::ToWizardId(3));
    Module().AddKnownBy(Moved, OldGameBridge::ToWizardId(2));
    const FOverlandEnchantmentSet Enchantments;
    const std::optional<FCityId> Found = Module().Found({{1, 1}, EPlane::Arcanus}, ERace::Troll, OldGameBridge::ToWizardId(1),
        OldGameBridge::ReadTownInput(Enchantments));
    ASSERT_TRUE(Found.has_value());
    Module().SetCapital({OldGameBridge::ToWizardId(2), {{5, 6}, EPlane::Myrror}, ERace::Troll, false});
    EXPECT_FALSE(OldGameBridge::AreTownsInStep());
    const int Count = _cities;
    Refresh();

    EXPECT_EQ(static_cast<int>(_cities), Count - 1);
    EXPECT_EQ(CopyBytes(_CITIES[0]), Unchanged);
    EXPECT_EQ(OldGameBridge::ToTownId(Slot), Moved);
    s_CITY Expected;
    std::memcpy(static_cast<void *>(&Expected), Changed.data(), Changed.size());
    Expected.population = 23;
    Expected.Pop_10s = 45;
    Expected.contacts |= (1 << 3) | (1 << 2);
    EXPECT_EQ(CopyBytes(_CITIES[Slot]), CopyBytes(Expected));
    EXPECT_EQ(_city_queues[Slot].products[5], 99);

    EXPECT_EQ(OldGameBridge::ToTownId(_cities - 1), *Found);
    EXPECT_EQ(_CITIES[_cities - 1].wx, 1);
    EXPECT_EQ(_CITIES[_cities - 1].race, ToIndex(ERace::Troll));
    EXPECT_EQ(_CITIES[_cities - 1].owner_idx, 1);
    EXPECT_EQ(_FORTRESSES[2].wx, 5);
    EXPECT_EQ(_FORTRESSES[2].wy, 6);
    EXPECT_EQ(_FORTRESSES[2].wp, 1);
    EXPECT_EQ(_FORTRESSES[2].active, ST_FALSE);
    EXPECT_EQ(_players[2].capital_race, ToIndex(ERace::Troll));
}


TEST(FOldGameTowns, EveryPartOfATownIsWrittenBack)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(Start());
    FTown Town = LookAt(Slot);
    Town.Name = "Rivendell";
    Town.Race = ERace::Troll;
    Town.Position = {{3, 4}, EPlane::Myrror};
    Town.Owner = OldGameBridge::ToWizardId(3);
    Town.Population = 21;
    Town.Growth = 58;
    Town.Size = 5;
    Town.Farmers = 19;
    Town.Buildings[static_cast<size_t>(ToIndex(EBuilding::Bank))] = EBuildingState::Built;
    Town.Buildings[static_cast<size_t>(ToIndex(EBuilding::Barracks))] = EBuildingState::Removed;
    Town.BuildingCount = 33;
    Town.bHasSoldBuilding = !Town.bHasSoldBuilding;
    Town.Enchantments[static_cast<size_t>(ToIndex(ECityEnchantment::Famine))] = OldGameBridge::ToWizardId(1);
    Town.NightshadeCount = 7;
    Town.Product = FProduct::Make(EBuilding::Library);
    Town.Production = 321;
    Town.Queue = {FProduct::Make(EBuilding::Library), FProduct{FProduct::EKind::Housing}};
    Town.Output = {201, 202, 203, 204, 205, 206};
    Town.KnownBy = {OldGameBridge::ToWizardId(2)};
    Module().Overwrite(Town);
    EXPECT_FALSE(OldGameBridge::AreTownsInStep());
    Refresh();
    EXPECT_EQ(LookAt(Slot), Town);
    EXPECT_EQ(OldGameBridge::ReadTowns()[Slot], Town);
}


TEST(FOldGameTowns, AreNoticedWhenTheyDiffer)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(Start());
    const auto Check = [](const std::string & What, const std::function<void()> & WriteRaw)
    {
        WriteRaw();
        EXPECT_FALSE(OldGameBridge::AreTownsInStep()) << What;
        OldGameBridge::TakeOverGame();
        EXPECT_TRUE(OldGameBridge::AreTownsInStep()) << What;
    };
    Check("town", [] { _CITIES[Slot].population.Refresh(static_cast<int8_t>(_CITIES[Slot].population + 1)); });
    Check("queue", []
    {
        _city_queues[Slot].products[0].Refresh(static_cast<int16_t>(ToIndex(EBuilding::Bank)));
        _city_queues[Slot].count.Refresh(1);
        if(LookAt(Slot).Queue == OldGameBridge::ReadTowns()[Slot].Queue)
        {
            _city_queues[Slot].count.Refresh(0);
        }
    });
    Check("fortress", [] { _FORTRESSES[1].wx.Refresh(static_cast<int8_t>(_FORTRESSES[1].wx + 1)); });
    Check("race of the capital", [] { _players[1].capital_race.Refresh(static_cast<uint8_t>(_players[1].capital_race + 1)); });
    Check("number of towns", [] { _cities_writable--; });
    Check("number of wizards", [] { _num_players--; });
    Check("vizier", [] { grand_vizier = ST_TRUE; });
    Check("order", []
    {
        const s_CITY First = _CITIES[Slot];
        const s_CITY Second = _CITIES[Slot + 1];
        std::memcpy(static_cast<void *>(&_CITIES[Slot]), static_cast<const void *>(&Second), sizeof(s_CITY));
        std::memcpy(static_cast<void *>(&_CITIES[Slot + 1]), static_cast<const void *>(&First), sizeof(s_CITY));
    });
    // The next one is not the one that was in the slot before.
    const FCityId Last = OldGameBridge::ToTownId(_cities - 1);
    _cities_writable--;
    OldGameBridge::AddTownSlot();
    EXPECT_NE(OldGameBridge::ToTownId(_cities - 1), Last);
    OldGameBridge::TakeOverGame();
    // One that only the module has
    Check("extra town", [] { Module().Adopt(LookAt(Slot)); });
}


// The session exists before a game is chosen, and the module follows its settings.
TEST(FOldGameTowns, OutpostsGrowWithTheDifficultyOfTheGame)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(Start());
    constexpr int TurnCount = 100;
    const FOverlandEnchantmentSet Enchantments = OldGameBridge::ReadOverlandEnchantments();
    std::vector<int> Growths;
    for(const int16_t Difficulty : {int16_t{god_Intro}, int16_t{god_Impossible}})
    {
        _difficulty = Difficulty;
        _CITIES[Slot].population = 0;
        _CITIES[Slot].Pop_10s = 0;
        OldGameBridge::TakeOverGame();
        Set_Random_Seed(Seed);
        for(int Turn = 0; Turn < TurnCount; Turn++)
        {
            Module().GrowOutposts(OldGameBridge::ReadTownInput(Enchantments));
        }
        const uint32_t RandomAfterwards = Get_Random_Seed();
        Growths.push_back(LookAt(Slot).Growth);

        Set_Random_Seed(Seed);
        for(int Turn = 0; Turn < TurnCount; Turn++)
        {
            All_Outpost_Population_Growth();
        }
        EXPECT_EQ(Growths.back(), _CITIES[Slot].Pop_10s) << "difficulty " << Difficulty;
        EXPECT_EQ(RandomAfterwards, Get_Random_Seed());
    }
    EXPECT_GT(Growths[1], Growths[0]);
}


// With the bonuses, the wizards and the units of the running game
TEST(FOldGameTowns, EarnTheSameInTheModule)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(Start());
    _difficulty = god_Impossible;
    OldGameBridge::TakeOverGame();
    const FOverlandEnchantmentSet Enchantments = OldGameBridge::ReadOverlandEnchantments();
    for(int16_t Index = 0; Index < _cities; Index++)
    {
        const FTownOutput Output = Module().CalculateOutput(OldGameBridge::ToTownId(Index), OldGameBridge::ReadTownInput(Enchantments));
        OldGameBridge::UpdateTown(Index);
        EXPECT_EQ(Output, LookAt(Index).Output) << "town " << Index;
    }
    EXPECT_TRUE(OldGameBridge::AreTownsInStep());
}


namespace
{

// A town of the person with some rebels, who come from hunger, whatever its race is
void MakeRebels(int Population)
{
    s_CITY & City = _CITIES[Person];
    ASSERT_EQ(City.owner_idx, Person);
    for(TOldTownField<int8_t> & Status : City.bldg_status)
    {
        Status = bs_NotBuilt;
    }
    City.enchantments[ToIndex(ECityEnchantment::Famine)] = 2;
    City.enchantments[ToIndex(ECityEnchantment::Pestilence)] = 2;
    _players[Person].tax_rate = 4;
    City.population = Population;
    City.farmer_count = 0;
    // More food than it eats, so it grows
    City.food_units = 30;
    City.construction = ToIndex(EBuilding::Housing);
    ASSERT_GT(OldGameBridge::CountRebels(Person), 0);
    ASSERT_EQ(City.farmer_count, 0);
}

int GetFarmersInModule()
{
    EXPECT_TRUE(OldGameBridge::AreTownsInStep());
    return LookAt(Person).Farmers;
}

} // namespace


TEST(FOldGameTowns, CountingRebelsCorrectsTheFarmers)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(Start());
    constexpr int Population = 10;
    ASSERT_NO_FATAL_FAILURE(MakeRebels(Population));
    const int Rebels = OldGameBridge::CountRebels(Person);

    // Just as many as there are people
    _CITIES[Person].farmer_count = Population - Rebels;
    EXPECT_EQ(OldGameBridge::CountRebels(Person), Rebels);
    EXPECT_EQ(GetFarmersInModule(), Population - Rebels);

    // One too many: everybody becomes a farmer.
    _CITIES[Person].farmer_count = Population - Rebels + 1;
    EXPECT_EQ(OldGameBridge::CountRebels(Person), Rebels);
    EXPECT_EQ(GetFarmersInModule(), Population);

    _CITIES[Person].farmer_count = Population + 5;
    EXPECT_EQ(OldGameBridge::CountRebels(Person), Rebels);
    EXPECT_EQ(GetFarmersInModule(), Population);

    _CITIES[Person].farmer_count = -2;
    EXPECT_EQ(OldGameBridge::CountRebels(Person), Rebels);
    EXPECT_EQ(GetFarmersInModule(), 0);
}


TEST(FOldGameTowns, OnlyHousingCorrectsTheFarmersWhenTheGrowthIsAsked)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(Start());
    constexpr int Population = 5;
    constexpr int TooMany = 9;
    ASSERT_NO_FATAL_FAILURE(MakeRebels(Population));
    s_CITY & City = _CITIES[Person];
    // Without hunger, or there is room for nobody
    City.enchantments[ToIndex(ECityEnchantment::Famine)] = 0;
    City.bldg_status[ToIndex(EBuilding::Granary)] = bs_Built;
    City.bldg_status[ToIndex(EBuilding::FarmersMarket)] = bs_Built;
    ASSERT_GT(OldGameBridge::GetMaximumPopulation(Person), Population);

    const auto GetFarmersAfterwards = [&]
    {
        City.farmer_count = TooMany;
        OldGameBridge::GetPopulationGrowth(Person);
        return GetFarmersInModule();
    };
    EXPECT_EQ(GetFarmersAfterwards(), Population);
    City.farmer_count = -2;
    EXPECT_GT(OldGameBridge::GetPopulationGrowth(Person), 0);
    EXPECT_EQ(GetFarmersInModule(), 0);

    City.construction = ToIndex(EBuilding::TradeGoods);
    EXPECT_EQ(GetFarmersAfterwards(), TooMany);
    City.construction = ToIndex(EBuilding::Housing);
    City.population = 1;
    EXPECT_EQ(GetFarmersAfterwards(), TooMany);

    // It does not get as far as Housing.
    City.population = 0;
    EXPECT_EQ(GetFarmersAfterwards(), TooMany);
    City.population = Population;
    City.food_units = 0;
    EXPECT_EQ(GetFarmersAfterwards(), TooMany);
    City.food_units = 30;
    City.population = OldGameBridge::GetMaximumPopulation(Person);
    EXPECT_EQ(GetFarmersAfterwards(), TooMany);
}


TEST(FOldGameTowns, OtherQuestionsDoNotChangeTheFarmers)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(Start());
    ASSERT_NO_FATAL_FAILURE(MakeRebels(10));
    _CITIES[Person].farmer_count = 25;
    EXPECT_GT(OldGameBridge::CountMinimumFarmers(Person), 0);
    EXPECT_GE(OldGameBridge::GetMaximumPopulation(Person), 0);
    EXPECT_EQ(GetFarmersInModule(), 25);
}


TEST(FOldGameTowns, OnlyTheAskedTownIsUpdated)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(Start());
    ASSERT_NO_FATAL_FAILURE(MakeRebels(10));
    s_CITY & City = _CITIES[Person];
    for(int Index = 0; Index < _cities; Index++)
    {
        _CITIES[Index].gold_units = 251;
        _CITIES[Index].mana_units = 252;
    }
    City.food_units = 253;
    City.production_units = 254;
    City.building_maintenance = 255;
    City.research_units = 250;
    City.farmer_count = 25;
    const char Name[LEN_CITY_NAME] = {'A', 'b', '\0', 'x', 'y', 'z'};      // more than the module knows
    City.name.SetBytes(Name);
    std::vector<std::vector<uint8_t>> Others;
    for(int Index = Person + 1; Index < _cities; Index++)
    {
        Others.push_back(CopyBytes(_CITIES[Index]));
    }

    const FOverlandEnchantmentSet Enchantments = OldGameBridge::ReadOverlandEnchantments();
    const FTownOutput Expected = Module().CalculateOutput(OldGameBridge::ToTownId(Person), OldGameBridge::ReadTownInput(Enchantments));
    s_CITY ExpectedCity = City;
    ExpectedCity.farmer_count = 10;
    ExpectedCity.food_units = Expected.Food;
    ExpectedCity.production_units = Expected.Production;
    ExpectedCity.gold_units = Expected.Gold;
    ExpectedCity.building_maintenance = Expected.Upkeep;
    ExpectedCity.research_units = Expected.Research;
    ExpectedCity.mana_units = Expected.Power;
    OldGameBridge::UpdateTown(Person);

    EXPECT_EQ(CopyBytes(City), CopyBytes(ExpectedCity));
    EXPECT_LT(Expected.Production, 254);
    EXPECT_EQ(LookAt(Person).Output, Expected);
    EXPECT_EQ(GetFarmersInModule(), 10);
    for(int Index = Person + 1; Index < _cities; Index++)
    {
        EXPECT_EQ(CopyBytes(_CITIES[Index]), Others[static_cast<size_t>(Index - Person - 1)]) << "town " << Index;
    }
}


// By marriage, from an independent town
TEST(FOldGameTowns, ATownThatJoinsAWizardIsUpdated)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(Start());
    const auto IsIndependent = [](const s_CITY & City) { return City.owner_idx == NEUTRAL_PLAYER_IDX; };
    const auto Index = static_cast<int16_t>(std::find_if(_CITIES, _CITIES + _cities, IsIndependent) - _CITIES);
    ASSERT_LT(Index, _cities);
    s_CITY & City = _CITIES[Index];
    City.bldg_status[ToIndex(EBuilding::Library)] = bs_Built;
    City.research_units = 0;
    events_table->marriage_status = es_Starting;
    events_table->marriage_player_idx = 1;
    events_table->marriage_neutral_city_idx = Index;
    _players[Person].Dipl.Contacted[1] = ST_FALSE;      // or a window tells the person
    Event_Twiddle();

    EXPECT_EQ(City.owner_idx, 1);
    EXPECT_GT(City.research_units, 0);
    const FOverlandEnchantmentSet Enchantments = OldGameBridge::ReadOverlandEnchantments();
    EXPECT_EQ(LookAt(Index).Output, Module().CalculateOutput(OldGameBridge::ToTownId(Index), OldGameBridge::ReadTownInput(Enchantments)));
    EXPECT_TRUE(OldGameBridge::AreTownsInStep());
}


// The town at the end of the list disappears, and the original goes on with what is left of it behind the last one.
TEST(FOldGameTowns, SettlersCanEmptyTheLastTown)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(Start());
    for(const bool bHasVizier : {false, true})
    {
        SCOPED_TRACE(bHasVizier ? "with vizier" : "without vizier");
        OldGameBridge::SetGrandVizier(bHasVizier);
        const int16_t Last = static_cast<int16_t>(_cities - 1);
        s_CITY & City = _CITIES[Last];
        City.owner_idx = Person;
        City.population = 1;
        City.farmer_count = 0;
        City.construction = ToIndex(EBuilding::FirstUnit) + ToIndex(EUnitType::HighManSettlers);
        City.Prod_Accu = 5000;
        const int UnitCount = _units;
        City_Apply_Production(Last);
        EXPECT_EQ(_cities, Last);
        EXPECT_EQ(_units, UnitCount + 1);
        EXPECT_TRUE(OldGameBridge::AreTownsInStep());
    }
}


// The window for producing does not refuse an outpost. The original shows the wrong town at times.
TEST(FOldGameTowns, AnOutpostTakesAQueueToo)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(Start());
    s_CITY & City = _CITIES[Person];
    City.population = 0;
    City.size = 0;
    s_CITY_QUEUE Queue = {};
    Queue.count = 2;
    Queue.products[0] = ToIndex(EBuilding::Barracks);
    Queue.products[1] = ToIndex(EBuilding::Housing);
    OldGameBridge::SetQueue(Person, Queue);
    EXPECT_EQ(City.construction, ToIndex(EBuilding::Barracks));
    EXPECT_EQ(_city_queues[Person].count, 2);
    EXPECT_EQ(LookAt(Person).Product, FProduct::Make(EBuilding::Barracks));
    EXPECT_TRUE(OldGameBridge::AreTownsInStep());
}


// Announced or not: every status but none
TEST(FOldGameTowns, APopulationBoomCountsFromItsFirstDay)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(Start());
    ASSERT_NO_FATAL_FAILURE(MakeRebels(5));
    s_CITY & City = _CITIES[Person];
    City.enchantments[ToIndex(ECityEnchantment::Famine)] = 0;
    City.bldg_status[ToIndex(EBuilding::Granary)] = bs_Built;
    City.bldg_status[ToIndex(EBuilding::FarmersMarket)] = bs_Built;
    City.construction = ToIndex(EBuilding::TradeGoods);
    events_table->Population_Boom_Status = 0;
    events_table->Population_Boom_Data = Person;
    const int Growth = OldGameBridge::GetPopulationGrowth(Person);
    ASSERT_GT(Growth, 0);
    for(const int16_t Status : {int16_t{1}, int16_t{2}, int16_t{3}})
    {
        events_table->Population_Boom_Status = Status;
        EXPECT_EQ(OldGameBridge::GetPopulationGrowth(Person), Growth * 2) << "status " << Status;
    }
    events_table->Population_Boom_Data = Slot;
    EXPECT_EQ(OldGameBridge::GetPopulationGrowth(Person), Growth);
}


// The module pays and creates units through the old tables.
TEST(FOldGameTowns, WhatTheModuleDoesIsInTheOldTables)
{
    SKIP_WITHOUT_OLD_GAME();
    ASSERT_NO_FATAL_FAILURE(Start());
    ASSERT_EQ(_CITIES[Person].owner_idx, Person);
    _players[Person].gold_reserve = 3000;
    _CITIES[Person].construction = ToIndex(EBuilding::FirstUnit) + ToIndex(EUnitType::Trireme);
    _CITIES[Person].Prod_Accu = 0;
    _city_queues[Person].count = 0;
    const FOverlandEnchantmentSet Enchantments = OldGameBridge::ReadOverlandEnchantments();
    const FTownInput Input = OldGameBridge::ReadTownInput(Enchantments);
    const int Price = Module().GetCostToBuy(OldGameBridge::ToTownId(Person), Input);
    ASSERT_GT(Price, 0);
    EXPECT_EQ(Module().Buy(OldGameBridge::ToTownId(Person), Input), EActionResult::Done);
    EXPECT_EQ(_players[Person].gold_reserve, 3000 - Price);

    const int UnitCount = _units;
    Module().Grow(Input, {});
    Refresh();
    EXPECT_GT(static_cast<int>(_units), UnitCount);
    EXPECT_TRUE(std::any_of(_UNITS + UnitCount, _UNITS + _units, [](const s_UNIT & Unit) { return Unit.type == ToIndex(EUnitType::Trireme); }));
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());
    EXPECT_TRUE(OldGameBridge::AreWizardsInStep());
}
