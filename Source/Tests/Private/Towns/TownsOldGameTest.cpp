// Towns against the old functions they replace, on real worlds, every turn, and again with what is rare in a game.

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "Towns/TownsOldWorld.h"

#include "MOX_DAT.h"
#include "MOX_DEF.h"
#include "random.h"

#include "AIBUILD.h"
#include "CITYCALC.h"
#include "City_ovr55.h"
#include "CityQueue.h"
#include "NEXTTURN.h"
#include "Outpost.h"
#include "ProdScr.h"
#include "Terrain.h"
#include "WZD_o059.h"
#include "WZD_o143.h"

#include "Support/OldGame.h"

using namespace TownFakes;


namespace
{

const FWizardId Human(HUMAN_PLAYER_IDX + 1);

// The old functions change the farmers even when they are only asked.
template<typename TQuestion>
int Ask(int Slot, TQuestion Question)
{
    const s_CITY Before = _CITIES[Slot];
    const int Answer = Question(static_cast<int16_t>(Slot));
    _CITIES[Slot] = Before;
    return Answer;
}


FProduct ToProduct(int Old)
{
    if(Old >= ToIndex(EBuilding::FirstUnit))
    {
        return FProduct::Make(static_cast<EUnitType>(Old - ToIndex(EBuilding::FirstUnit)));
    }
    return FProduct::Make(static_cast<EBuilding>(Old));
}


std::vector<int> GetAllProducts()
{
    std::vector<int> Products;
    for(int Building = ToIndex(EBuilding::Barracks); Building < NUM_BUILDINGS; Building++)
    {
        Products.push_back(Building);
    }
    for(int Type = ToIndex(EUnitType::Trireme); Type < NUM_UNIT_TYPES; Type++)
    {
        Products.push_back(ToIndex(EBuilding::FirstUnit) + Type);
    }
    return Products;
}


// The old function chooses, in a world as the new modules have it at this moment.
void LetViziersChoose(const FNewTowns & New, FCityId Id)
{
    FTown Town = *New.Towns->Find(Id);
    if((Town.Owner != Human) || Town.IsOutpost() || (Town.Product.Kind != FProduct::EKind::Undecided))
    {
        return;
    }
    const FOldState Before;
    const std::vector<FCityId> All = New.Towns->GetAll();
    const auto Slot = static_cast<size_t>(std::find(All.begin(), All.end(), Id) - All.begin());
    std::vector<FUnit> Units;
    for(const FUnitId Unit : New.Units->GetAll())
    {
        Units.push_back(*New.Units->Find(Unit));
    }
    OldGameBridge::WriteUnits(Units);
    OldGameBridge::WriteTowns(New.GetAll());
    Reset_City_Area_Bitfields();
    Player_Colony_Autobuild_HP(static_cast<int16_t>(Slot));
    Town.Product = OldGameBridge::ReadTowns()[Slot].Product;
    Town.BuildingCount = _CITIES[Slot].bldg_cnt;    // counted again while it looks for possible products
    const uint32_t Seed = Get_Random_Seed();
    Before.Restore();
    Set_Random_Seed(Seed);
    New.Towns->Overwrite(Town);
}


class FTownsAgainstOldGame : public FOldWorldTest
{
protected:
    // Runs the old and the new code on the same world, with the same random numbers. The old world is as before afterwards.
    template<typename TOldCode, typename TNewCode>
    void Compare(TOldCode OldCode, TNewCode NewCode)
    {
        const FOldState Before;
        g_bldg_msg_ctr = 0;
        Initialize_Reports();
        OldCode();
        Delete_Dead_Units();
        const std::vector<FTown> OldTowns = ToComparable(OldGameBridge::ReadTowns());
        const std::vector<FUnit> OldUnits = OldGameBridge::ReadUnits();
        const std::vector<int> OldGold = ReadGold();
        const uint32_t OldSeed = Get_Random_Seed();
        Before.Restore();

        FNewTowns New;
        NewCode(New);
        ExpectSameTowns(ToComparable(New.GetAll()), OldTowns);
        ExpectSameUnits(New, OldUnits);
        EXPECT_EQ(ReadGold(), OldGold);
        EXPECT_EQ(Get_Random_Seed(), OldSeed);
        Before.Restore();
    }

    static std::vector<int> ReadGold()
    {
        std::vector<int> Gold;
        std::transform(_players, _players + _num_players, std::back_inserter(Gold), [](const s_WIZARD & Wizard) { return static_cast<int>(Wizard.gold_reserve); });
        return Gold;
    }

    static void ExpectSameUnits(const FNewTowns & New, std::vector<FUnit> OldUnits)
    {
        const std::vector<FUnitId> Ids = New.Units->GetAll();
        ASSERT_EQ(Ids.size(), OldUnits.size());
        for(size_t Index = 0; Index < Ids.size(); Index++)
        {
            FUnit Unit = *New.Units->Find(Ids[Index]);
            FUnit & Old = OldUnits[Index];
            Unit.Id = Old.Id;
            Unit.RoadStart = Old.RoadStart;     // of a new unit it is what an earlier one in the slot had there
            ASSERT_EQ(Unit, Old) << "unit " << Index << " type " << ToIndex(Unit.Type) << "/" << ToIndex(Old.Type) << " level " << Unit.Level << "/"
                << Old.Level << " weapons " << Unit.Weapons << "/" << Old.Weapons << " experience " << Unit.Experience << "/" << Old.Experience;
        }
    }

    void CompareValues();
    void CompareCosts();
    void ComparePossibleProducts();
    void CompareOutput();
    void CompareTotals();
    void CompareQueues();
    void CompareBuying();
    void CompareSelling();
    void CompareOwners();
    void CompareDamage();
    void CompareFounding();
    void CompareDestruction();
    void CompareOutposts();
    void CompareGrowth();
    void CompareRemovedBuildings();
    void CompareAll();

    int SharedCount = 0;
    int SoldCount = 0;
    int NeededCount = 0;
    int BoughtCount = 0;
    int DamagedCount = 0;
    int DestroyedCount = 0;
    int FoundedCount = 0;
    int DesertedCount = 0;
    int FinishedCount = 0;
    int EvictedCount = 0;
    int SettledCount = 0;
    int TooManyCount = 0;
    int ImpossibleCount = 0;
};


void FTownsAgainstOldGame::CompareValues()
{
    const FNewTowns New;
    for(int Slot = 0; Slot < _cities; Slot++)
    {
        SCOPED_TRACE("town " + std::to_string(Slot) + " of " + std::to_string(_CITIES[Slot].owner_idx));
        const FCityId Town = ToTownId(Slot);
        ASSERT_EQ(New.Towns->GetRebels(Town, New.Input), Ask(Slot, City_Rebel_Count));
        ASSERT_EQ(New.Towns->GetMaximumPopulation(Town, New.Input), Ask(Slot, City_Maximum_Size));
        ASSERT_EQ(New.Towns->GetMinimumFarmers(Town, New.Input), Ask(Slot, City_Minimum_Farmers));
        ASSERT_EQ(New.Towns->GetPopulationGrowth(Town, New.Input).Growth, Ask(Slot, City_Growth_Rate));
        SharedCount += (City_Area_Square_Is_Shared(_CITIES[Slot].wx, _CITIES[Slot].wy, _CITIES[Slot].wp) != ST_FALSE) ? 1 : 0;
    }
}


void FTownsAgainstOldGame::CompareCosts()
{
    const FNewTowns New;
    for(int Slot = 0; Slot < _cities; Slot += 3)
    {
        const FCityId Town = ToTownId(Slot);
        for(const int Product : GetAllProducts())
        {
            const int Old = Ask(Slot, [Product](int16_t Index)
            {
                _CITIES[Index].construction = static_cast<int16_t>(Product);
                return City_Current_Product_Cost(Index);
            });
            ASSERT_EQ(New.Towns->GetCost(Town, ToProduct(Product), New.Input), Old) << "town " << Slot << " product " << Product;
            const int OldLeft = City_Production_Cost(static_cast<int16_t>(Product), static_cast<int16_t>(Slot));
            ASSERT_EQ(std::max(New.Towns->GetCost(Town, ToProduct(Product), New.Input) - New.Towns->Find(Town)->Production, 0), OldLeft);
        }
    }
    for(int Slot = 0; Slot < _cities; Slot++)
    {
        // The production of an independent town is whatever was in memory when the world was made, and buying it would not fit into 16 bits.
        if((_CITIES[Slot].construction != ToIndex(EBuilding::Auto)) && (_CITIES[Slot].owner_idx != NEUTRAL_PLAYER_IDX))
        {
            ASSERT_EQ(New.Towns->GetCostToBuy(ToTownId(Slot), New.Input), City_Cost_To_Buy_Product(static_cast<int16_t>(Slot))) << Slot;
        }
    }
}


void FTownsAgainstOldGame::ComparePossibleProducts()
{
    const FNewTowns New;
    for(int Slot = 0; Slot < _cities; Slot += 2)
    {
        const FCityId Town = ToTownId(Slot);
        std::vector<FProduct> Queue = New.Towns->Find(Town)->Queue;
        if(!Queue.empty())
        {
            Queue.pop_back();
        }
        for(const int Product : GetAllProducts())
        {
            const auto CanOldTown = [&](size_t QueuedCount)
            {
                return City_Can_Produce(static_cast<int16_t>(Slot), static_cast<int16_t>(Product), &_city_queues[Slot], static_cast<int16_t>(QueuedCount)) != ST_FALSE;
            };
            ASSERT_EQ(New.Towns->CanProduce(Town, ToProduct(Product), {}, New.Input), CanOldTown(0)) << "town " << Slot << " product " << Product;
            ASSERT_EQ(New.Towns->CanProduce(Town, ToProduct(Product), Queue, New.Input), CanOldTown(Queue.size())) << "town " << Slot << " product " << Product;
        }
    }
}


void FTownsAgainstOldGame::CompareOutput()
{
    std::vector<FTownOutput> Asked;
    Compare([] { All_City_Calculations(); }, [&Asked](const FNewTowns & New)
    {
        for(const FCityId Town : New.Towns->GetAll())
        {
            Asked.push_back(New.Towns->CalculateOutput(Town, New.Input));
            New.Towns->Update(Town, New.Input);
            ASSERT_EQ(Asked.back(), New.Towns->Find(Town)->Output);
        }
    });
}


void FTownsAgainstOldGame::CompareTotals()
{
    const FNewTowns New;
    const FPowerInput Power = OldGameBridge::ReadPowerInput();
    for(int16_t Player = 0; Player < _num_players; Player++)
    {
        const FWizardId Wizard = OldGameBridge::ToWizardId(Player);
        const FTownTotals Totals = New.Towns->GetTotals(Wizard);
        int SpareFood = 0;
        int Research = 0;
        int Upkeep = 0;
        for(int16_t Slot = 0; Slot < _cities; Slot++)
        {
            const s_CITY & City = _CITIES[Slot];
            SpareFood += (City.owner_idx == Player) ? (City.food_units - City.population) : 0;
            Research += (City.owner_idx == Player) ? static_cast<int>(City.research_units) : 0;
            Upkeep += Player_City_Enchantments_Upkeep(Slot, Player);
        }
        const FGoldIncomeInput Income = OldGameBridge::ReadGoldIncomeInput(Wizard);
        EXPECT_EQ(Totals.Gold, Income.TownGold);
        EXPECT_EQ(Totals.SpareFoodHalves, Income.TownFood);
        EXPECT_EQ(Totals.SpareFood, SpareFood);
        EXPECT_EQ(Totals.Research, Research);
        EXPECT_EQ(Totals.Power, Power.Wizards[static_cast<size_t>(Player)].TownPower);
        EXPECT_EQ(New.Towns->GetEnchantmentUpkeep(Wizard), Upkeep);
    }
}


// A queue is refused exactly when the old production window would drop something.
void FTownsAgainstOldGame::CompareQueues()
{
    const FOldState Before;
    for(int Slot = 0; Slot < _cities; Slot++)
    {
        if((_CITIES[Slot].owner_idx != HUMAN_PLAYER_IDX) || (_CITIES[Slot].population == 0))
        {
            continue;
        }
        FillQueue(Slot);
        for(int Index = ToIndex(EBuilding::Barracks); Index < NUM_BUILDINGS; Index++)
        {
            _CITIES[Slot].bldg_status[Index] = Maybe(5) ? int{bs_NotBuilt} : static_cast<int>(_CITIES[Slot].bldg_status[Index]);
        }
        const std::vector<FProduct> Queue = OldGameBridge::ReadTowns()[static_cast<size_t>(Slot)].Queue;
        s_CITY_QUEUE OldQueue = _city_queues[Slot];
        const bool bIsPossible = (City_Queue_Remove_Unavailable(&OldQueue, static_cast<int16_t>(Slot)) == 0);
        const s_CITY City = _CITIES[Slot];
        Do_City_Calculations(static_cast<int16_t>(Slot));
        const FTown Expected = OldGameBridge::ReadTowns()[static_cast<size_t>(Slot)];
        _CITIES[Slot] = City;

        _city_queues[Slot].count = 0;
        const FNewTowns New;
        const EActionResult Result = New.Towns->SetQueue(ToTownId(Slot), Queue, New.Input);
        ASSERT_EQ(Result, bIsPossible ? EActionResult::Done : EActionResult::NotPossible);
        if(bIsPossible)
        {
            ExpectSameTowns({*New.Towns->Find(ToTownId(Slot))}, {Expected});
        }
    }
    Before.Restore();
}


void FTownsAgainstOldGame::CompareBuying()
{
    for(int16_t Slot = 0; Slot < _cities; Slot++)
    {
        const s_CITY & City = _CITIES[Slot];
        const bool bHasProduct = (City.construction >= ToIndex(EBuilding::Barracks)) && (City_Production_Cost(City.construction, Slot) > 0);
        if((City.owner_idx == NEUTRAL_PLAYER_IDX) || (City.population == 0) || !bHasProduct || Maybe(60))
        {
            continue;
        }
        const int16_t Player = City.owner_idx;
        if(City_Cost_To_Buy_Product(Slot) > _players[Player].gold_reserve)
        {
            const FNewTowns New;
            ASSERT_EQ(New.Towns->Buy(ToTownId(Slot), New.Input), EActionResult::NotEnoughGold);
            continue;
        }
        Compare([=] { Player_City_Buy_Production(Player, Slot); },
            [=](const FNewTowns & New) { EXPECT_EQ(New.Towns->Buy(ToTownId(Slot), New.Input), EActionResult::Done); });
        BoughtCount++;
    }
}


void FTownsAgainstOldGame::CompareSelling()
{
    for(int16_t Slot = 0; Slot < _cities; Slot++)
    {
        if(_CITIES[Slot].owner_idx != HUMAN_PLAYER_IDX)
        {
            continue;
        }
        _CITIES[Slot].sold_building = ST_FALSE;
        for(int16_t Building = static_cast<int16_t>(ToIndex(EBuilding::Barracks)); Building < NUM_BUILDINGS; Building++)
        {
            if((_CITIES[Slot].bldg_status[Building] != bs_Built) || (_CITIES[Slot].construction == ToIndex(EBuilding::Auto)))
            {
                continue;
            }
            const FSellAnswer Answer = FNewTowns().Towns->CanSell(ToTownId(Slot), static_cast<EBuilding>(Building));
            int16_t NeededBy = 0;
            if(City_Building_Has_Requirement(Building, Slot, &NeededBy) != ST_TRUE)
            {
                ASSERT_EQ(Answer.Result, ESellResult::NeededByBuilding);
                ASSERT_EQ(ToIndex(Answer.NeededBy), NeededBy);
                NeededCount++;
                continue;
            }
            const bool bStopsProduct = (City_Building_Not_Needed_For_Product(Slot, Building) == ST_FALSE);
            ASSERT_EQ(Answer.Result, bStopsProduct ? ESellResult::NeededByProduct : ESellResult::Possible);
            ASSERT_EQ(Answer.Gold, City_Sell_Building_Value(Building, Slot));
            if(Maybe(70))
            {
                continue;
            }
            // As City_Screen() does
            Compare([=]
            {
                City_Sell_Building(Building, Slot, City_Sell_Building_Value(Building, Slot));
                City_Queue_Refresh(Slot);
                Do_City_Calculations(Slot);
                _CITIES[Slot].sold_building = ST_TRUE;
            },
            [=](const FNewTowns & New) { EXPECT_EQ(New.Towns->Sell(ToTownId(Slot), static_cast<EBuilding>(Building), New.Input), EActionResult::Done); });
            SoldCount++;
        }
    }
}


void FTownsAgainstOldGame::CompareOwners()
{
    for(int Attempt = 0; Attempt < 5; Attempt++)
    {
        const int16_t Slot = static_cast<int16_t>(Pick(_cities));
        const int16_t OldOwner = _CITIES[Slot].owner_idx;
        const int16_t NewOwner = static_cast<int16_t>(Pick(NEUTRAL_PLAYER_IDX + 1));
        const auto TownCount = std::count_if(_CITIES, _CITIES + _cities, [=](const s_CITY & City) { return City.owner_idx == OldOwner; });
        const bool bDefeatsWizard = (OldOwner != NEUTRAL_PLAYER_IDX) && ((Player_Fortress_City(OldOwner) == Slot) || (TownCount < 2));
        if(bDefeatsWizard || ((NewOwner >= _num_players) && (NewOwner != NEUTRAL_PLAYER_IDX)))
        {
            continue;
        }
        Compare([=] { Change_City_Ownership(Slot, NewOwner); },
            [=](const FNewTowns & New) { New.Towns->SetOwner(ToTownId(Slot), OldGameBridge::ToWizardId(NewOwner), New.Input); });
    }
}


void FTownsAgainstOldGame::CompareDamage()
{
    for(int Attempt = 0; Attempt < 8; Attempt++)
    {
        const int16_t Slot = static_cast<int16_t>(Pick(_cities));
        const int16_t PopulationLost = static_cast<int16_t>(Pick(4));
        const int16_t Percent = static_cast<int16_t>(Maybe(20) ? 0 : (1 + Pick(60)));
        std::array<int16_t, NUM_BUILDINGS> OldList = {};
        const int CountBefore = _cities;
        int OldReportCount = 0;
        bool bIsGone = false;
        Compare([&]
        {
            Apply_Damage_To_City(Slot, PopulationLost, Percent, OldList.data());
            OldReportCount = g_bldg_msg_ctr;
            bIsGone = (_cities < CountBefore);
        },
        [&](const FNewTowns & New)
        {
            std::vector<int> Expected(OldList.begin(), std::find(OldList.begin(), OldList.end(), 0));
            std::vector<int> Lost;
            for(const EBuilding Building : New.Towns->Damage(ToTownId(Slot), PopulationLost, Percent, New.Input))
            {
                Lost.push_back(ToIndex(Building));
            }
            EXPECT_EQ(Lost, Expected);
            EXPECT_EQ(New.CountReports(FTownReport::EKind::ProductImpossible, Human), OldReportCount);
            DamagedCount += static_cast<int>(Lost.size());
        });
        DestroyedCount += bIsGone ? 1 : 0;
    }
}


void FTownsAgainstOldGame::CompareDestruction()
{
    const int16_t Slot = static_cast<int16_t>(Pick(_cities));
    Compare([=] { Destroy_City(Slot); }, [=](const FNewTowns & New) { New.Towns->Destroy(ToTownId(Slot)); });
}


// By a computer player. For a person the old code opens windows. The settlers and the name are up to the caller.
void FTownsAgainstOldGame::CompareFounding()
{
    const int16_t X = static_cast<int16_t>(Pick(WORLD_WIDTH));
    const int16_t Y = static_cast<int16_t>(Pick(WORLD_HEIGHT));
    const int16_t Plane = static_cast<int16_t>(Pick(NUM_PLANES));
    const int16_t Race = static_cast<int16_t>(Pick(NUM_RACES));
    const int16_t Player = static_cast<int16_t>(1 + Pick(_num_players - 1));
    if((Map_Square_Survey(X, Y, Plane) != 0) || (_cities >= MAX_CITY_COUNT - 1))
    {
        return;
    }
    const FOldState Before;
    _CITIES[_cities].farmer_count = 0;      // the old code leaves what was there
    Create_Outpost(X, Y, Plane, Race, Player, 0);
    FTown Expected = ToComparable(OldGameBridge::ReadTowns()).back();
    Before.Restore();

    const FNewTowns New;
    const FMapPosition Position{{X, Y}, static_cast<EPlane>(Plane)};
    const std::optional<FCityId> Id = New.Towns->Found(Position, static_cast<ERace>(Race), OldGameBridge::ToWizardId(Player), New.Input);
    ASSERT_TRUE(Id.has_value());
    // The old code explores the map for the person instead.
    if(New.Enchantments.Has(Human, EOverlandEnchantment::Awareness))
    {
        Expected.KnownBy.insert(Expected.KnownBy.begin(), Human);
    }
    Expected.Name.clear();
    ExpectSameTowns(ToComparable({*New.Towns->Find(*Id)}), {Expected});
    FoundedCount++;
}


void FTownsAgainstOldGame::CompareOutposts()
{
    const FOldState Before;
    // From here on the old code looks at the wrong memory.
    for(int Slot = CITY_AREA_SIZE; Slot < _cities; Slot++)
    {
        _CITIES[Slot].population = std::max(static_cast<int>(_CITIES[Slot].population), 1);
    }
    Compare([] { All_Outpost_Population_Growth(); }, [](const FNewTowns & New) { New.Towns->GrowOutposts(New.Input); });
    Before.Restore();
}


void FTownsAgainstOldGame::CompareGrowth()
{
    const FOldState Before;
    MakeRoomInTowns();
    if(Maybe(10))
    {
        constexpr std::array UnitCounts = {950, 951, 980, 981, 998, 999};
        AddUnits(UnitCounts[static_cast<size_t>(Pick(static_cast<int>(UnitCounts.size())))]);
    }
    for(int16_t Slot = 0; Slot < _cities; Slot++)
    {
        // They belong to Spells, and the old code calls them in between.
        for(const ECityEnchantment Enchantment : {ECityEnchantment::Consecration, ECityEnchantment::StreamOfLife, ECityEnchantment::ChaosRift,
            ECityEnchantment::GaiasBlessing, ECityEnchantment::Nightshade})
        {
            _CITIES[Slot].enchantments[ToIndex(Enchantment)] = 0;
        }
        if(_CITIES[Slot].owner_idx == HUMAN_PLAYER_IDX)
        {
            City_Queue_Sync(Slot);      // or the town after one that disappears gets a product from memory that was never set
        }
    }
    // When a town disappears, the old event goes on in another one. So it is in the first town here, which has enough people to stay.
    events_table->Population_Boom_Data = 0;
    _CITIES[0].population = std::max(static_cast<int>(_CITIES[0].population), 4);
    Reset_City_Road_Connection_Bitfields();

    std::array<int, 5> OldReports = {};
    const int TownsBefore = _cities;
    const int UnitsBefore = _units;
    int TownsAfter = 0;
    int UnitsAfter = 0;
    Compare([&]
    {
        Apply_City_Changes();
        OldReports = {MSG_CityGrowth_Count, MSG_CityDeath_Count, MSG_CityGained_Count, MSG_CityLost_Count, g_bldg_msg_ctr};
        TownsAfter = _cities;
        Delete_Dead_Units();
        UnitsAfter = _units;
    },
    [&](const FNewTowns & New)
    {
        // Towns of wizards have room here, and a unit of a neutral town is lost in the old code, too.
        int NoRoomCount = 0;
        New.Towns->Grow(New.Input, {.AfterTown = [&New](FCityId Town) { LetViziersChoose(New, Town); }, .HasNoRoom = [&New, &NoRoomCount](FUnitId Unit)
        {
            EXPECT_FALSE(New.Units->Find(Unit)->Owner.IsValid());
            New.Units->Remove(Unit, EUnitLoss::Dismissed);
            NoRoomCount++;
        }});
        int Buildings = 0;
        for(const FTownReport & Report : New.Reports)
        {
            const bool bIsBuilding = (Report.Kind == FTownReport::EKind::ProductFinished) && (Report.Product.Kind == FProduct::EKind::Building);
            Buildings += (bIsBuilding && (Report.Owner == Human)) ? 1 : 0;
        }
        const std::array<int, 5> NewReports = {New.CountReports(FTownReport::EKind::Grew, Human), New.CountReports(FTownReport::EKind::Shrank, Human),
            New.CountReports(FTownReport::EKind::BecameTown, Human), New.CountReports(FTownReport::EKind::Deserted, Human), Buildings};
        EXPECT_EQ(NewReports, OldReports);

        const int Deserted = static_cast<int>(std::count_if(New.Reports.begin(), New.Reports.end(),
            [](const FTownReport & Report) { return Report.Kind == FTownReport::EKind::Deserted; }));
        const int Finished = static_cast<int>(std::count_if(New.Reports.begin(), New.Reports.end(),
            [](const FTownReport & Report) { return (Report.Kind == FTownReport::EKind::ProductFinished) && (Report.Product.Kind == FProduct::EKind::Unit); }));
        DesertedCount += Deserted;
        SettledCount += TownsBefore - TownsAfter - Deserted;
        FinishedCount += Finished;
        TooManyCount += static_cast<int>(std::count_if(New.Reports.begin(), New.Reports.end(),
            [](const FTownReport & Report) { return Report.Kind == FTownReport::EKind::TooManyUnits; }));
        EXPECT_EQ(NoRoomCount, (UnitsBefore + Finished) - UnitsAfter);
        EvictedCount += NoRoomCount;
    });
    Before.Restore();
}


void FTownsAgainstOldGame::CompareRemovedBuildings()
{
    const FOldState Before;
    for(int Slot = 0; Slot < _cities; Slot++)
    {
        for(int Index = ToIndex(EBuilding::Barracks); Index < NUM_BUILDINGS; Index++)
        {
            TOldTownField<int8_t> & Status = _CITIES[Slot].bldg_status[Index];
            Status = ((Status == bs_Built) && Maybe(20)) ? int{bs_Removed} : static_cast<int>(Status);
        }
    }
    Compare([&]
    {
        All_City_Removed_Buildings();
        for(int16_t Slot = 0; Slot < _cities; Slot++)
        {
            // Next_Turn_Proc() does this for towns with a message that something can not be produced any more.
            if((_CITIES[Slot].owner_idx == HUMAN_PLAYER_IDX) && (_CITIES[Slot].construction != ToIndex(EBuilding::Auto)))
            {
                g_bldg_msg_ctr = 0;
                City_Check_Production(Slot);
                if(g_bldg_msg_ctr > 0)
                {
                    ImpossibleCount++;
                    City_Queue_Refresh(Slot);
                }
            }
            _CITIES[Slot].sold_building = ST_FALSE;
        }
    },
    [](const FNewTowns & New) { New.Towns->ForgetRemovedBuildings(); });
    Before.Restore();
}


void FTownsAgainstOldGame::CompareAll()
{
    CompareValues();
    CompareCosts();
    ComparePossibleProducts();
    CompareOutput();
    CompareTotals();
    CompareQueues();
    CompareBuying();
    CompareSelling();
    CompareOwners();
    CompareDamage();
    CompareFounding();
    CompareDestruction();
    CompareOutposts();
    CompareGrowth();
    CompareRemovedBuildings();
}

} // namespace


TEST_P(FTownsAgainstOldGame, EveryTurn)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(static_cast<uint32_t>(GetParam()));
    for(int Turn = 1; Turn <= 60; Turn++)
    {
        SCOPED_TRACE("turn " + std::to_string(Turn));
        FOldGame::TakeSnapshot();
        CompareAll();
        for(int Attempt = 0; (Attempt < 4) && !HasFailure(); Attempt++)
        {
            SCOPED_TRACE("rare things " + std::to_string(Attempt));
            AddWhatIsRare();
            CompareAll();
        }
        if(HasFailure())
        {
            return;
        }
        FOldGame::RestoreSnapshot();
        grand_vizier = ST_FALSE;
        Reset_City_Area_Bitfields();
        FOldGame::PlayTurn();
    }

    // The rare cases must really have been there.
    EXPECT_GT(SharedCount, 500);
    EXPECT_GT(SoldCount, 50);
    EXPECT_GT(NeededCount, 100);
    EXPECT_GT(BoughtCount, 100);
    EXPECT_GT(DamagedCount, 500);
    EXPECT_GT(DestroyedCount, 50);
    EXPECT_GT(FoundedCount, 20);
    EXPECT_GT(DesertedCount, 50);
    EXPECT_GT(FinishedCount, 300);
    EXPECT_GT(EvictedCount, 3);
    EXPECT_GT(SettledCount, 10);
    EXPECT_GT(TooManyCount, 5);
    EXPECT_GT(ImpossibleCount, 5);
}

INSTANTIATE_TEST_SUITE_P(Seeds, FTownsAgainstOldGame, testing::Values(12345, 777, 42));
