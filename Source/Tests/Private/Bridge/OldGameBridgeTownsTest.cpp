#include <array>
#include <cstring>
#include <vector>

#include <gtest/gtest.h>

#include "OldGameBridge.h"
#include "OldGameData.h"

#include "MOM_DAT.h"
#include "MOX_DAT.h"

#include "CITYCALC.h"
#include "Terrain.h"

#include "Support/OldGame.h"

class FOldGameBridgeTownsTest : public testing::Test
{
protected:
    static void Start(int TurnCount)
    {
        FOldGame::StartNewWorld(777);
        for(int Turn = 0; Turn < TurnCount; Turn++)
        {
            FOldGame::PlayTurn();
        }
    }
};


TEST_F(FOldGameBridgeTownsTest, KeepsTheTowns)
{
    SKIP_WITHOUT_OLD_GAME();
    Start(60);

    const std::vector<FTown> Towns = OldGameBridge::ReadTowns();
    ASSERT_EQ(Towns.size(), static_cast<size_t>(_cities));
    std::vector<s_CITY> Before(_CITIES, _CITIES + _cities);
    OldGameBridge::WriteTowns(Towns);
    EXPECT_EQ(OldGameBridge::ReadTowns(), Towns);
    for(size_t Slot = 0; Slot < Towns.size(); Slot++)
    {
        s_CITY After = _CITIES[Slot];
        std::memcpy(After.name, Before[Slot].name, sizeof(After.name));     // what is behind the end of the name means nothing
        // In a new world these two have what was in memory: the flag is any number, the contacts have bits of players that do not exist.
        After.sold_building = Before[Slot].sold_building;
        After.contacts = Before[Slot].contacts;
        for(size_t Byte = 0; Byte < sizeof(After); Byte++)
        {
            EXPECT_EQ(reinterpret_cast<const uint8_t *>(&After)[Byte], reinterpret_cast<const uint8_t *>(&Before[Slot])[Byte]) << "town " << Slot << ", byte " << Byte;
        }
    }
}


TEST_F(FOldGameBridgeTownsTest, KnowsTheCapitalsAlsoWithoutAFortress)
{
    SKIP_WITHOUT_OLD_GAME();
    Start(0);
    _FORTRESSES[1].active = ST_FALSE;
    const std::vector<FCapital> Capitals = OldGameBridge::ReadCapitals();
    ASSERT_EQ(Capitals.size(), static_cast<size_t>(_num_players));
    for(size_t Player = 0; Player < Capitals.size(); Player++)
    {
        const s_FORTRESS & Old = _FORTRESSES[Player];
        const FMapPosition Position{{Old.wx, Old.wy}, static_cast<EPlane>(static_cast<int>(Old.wp))};
        const FCapital Expected{OldGameBridge::ToWizardId(static_cast<int>(Player)), Position, static_cast<ERace>(_players[Player].capital_race), Player != 1};
        EXPECT_EQ(Capitals[Player], Expected) << "player " << Player;
    }
}


TEST_F(FOldGameBridgeTownsTest, HasTheTables)
{
    SKIP_WITHOUT_OLD_GAME();
    Start(0);

    const FTownTables Tables = OldGameBridge::MakeTownTables();
    ASSERT_EQ(Tables.Buildings.size(), static_cast<size_t>(NUM_BUILDINGS));
    ASSERT_EQ(Tables.Races.size(), static_cast<size_t>(NUM_RACES));
    for(size_t Index = 0; Index < Tables.Buildings.size(); Index++)
    {
        EXPECT_EQ(Tables.Buildings[Index].Name, bldg_data_table[Index].name);
        EXPECT_EQ(Tables.Buildings[Index].Cost, bldg_data_table[Index].construction_cost);
    }
    EXPECT_EQ(Tables.Buildings[static_cast<size_t>(ToIndex(EBuilding::Sawmill))].NeedsTerrain, ETownTerrain::Forest);
    EXPECT_EQ(Tables.Buildings[static_cast<size_t>(ToIndex(EBuilding::ShipwrightsGuild))].NeedsTerrain, ETownTerrain::Water);
    EXPECT_EQ(Tables.Buildings[static_cast<size_t>(ToIndex(EBuilding::Cathedral))].Needs[0], EBuilding::Parthenon);
    for(size_t Ruler = 0; Ruler < NUM_RACES; Ruler++)
    {
        for(size_t Race = 0; Race < NUM_RACES; Race++)
        {
            EXPECT_EQ(Tables.Races[Ruler].Unrest[Race], TBL_Unrest[Ruler][Race]);
        }
    }
}


// Shared squares give half. The map must know what they give without that.
TEST_F(FOldGameBridgeTownsTest, KnowsWhatTheLandGives)
{
    SKIP_WITHOUT_OLD_GAME();
    Start(0);
    // Two towns that share land
    ASSERT_GE(_cities, 2);
    const auto GetFood = [](FMapSquare Square, EPlane Plane) { return OldGameBridge::GetTownMap().GetSquare(FMapPosition{Square, Plane}).FoodHalves; };
    std::vector<int> FoodBefore;
    for(size_t Index = 0; Index < 2 * WORLD_SIZE; Index++)
    {
        FoodBefore.push_back(GetFood(FMapSquare::FromIndex(Index % WORLD_SIZE), static_cast<EPlane>(Index / WORLD_SIZE)));
    }
    _CITIES[1].wx = static_cast<int8_t>((_CITIES[0].wx < 30) ? (_CITIES[0].wx + 2) : (_CITIES[0].wx - 2));
    _CITIES[1].wy = _CITIES[0].wy;
    _CITIES[1].wp = _CITIES[0].wp;
    Reset_City_Area_Bitfields();

    int SharedCount = 0;
    int SharedFood = 0;
    for(const EPlane Plane : {EPlane::Arcanus, EPlane::Myrror})
    {
        for(size_t Index = 0; Index < WORLD_SIZE; Index++)
        {
            const FMapSquare Square = FMapSquare::FromIndex(Index);
            const int16_t OldPlane = static_cast<int16_t>(Plane);
            const FTownSquare Land = OldGameBridge::GetTownMap().GetSquare(FMapPosition{Square, Plane});
            const bool bIsShared = (City_Area_Square_Is_Shared(Square.X, Square.Y, OldPlane) != ST_FALSE);
            EXPECT_EQ(Land.FoodHalves, FoodBefore[(static_cast<size_t>(Plane) * WORLD_SIZE) + Index]) << Square.X << "," << Square.Y;
            EXPECT_EQ(Land.FoodHalves / (bIsShared ? 2 : 1), Square_Food_x2(Square.X, Square.Y, OldPlane)) << Square.X << "," << Square.Y;
            SharedFood += bIsShared ? Land.FoodHalves : 0;
            for(const int16_t bHasGaia : std::array<int16_t, 2>{ST_FALSE, ST_TRUE})
            {
                const int Percent = Land.ProductionPercent * ((Land.bIsForest && (bHasGaia == ST_TRUE)) ? 2 : 1);
                EXPECT_EQ(Percent / (bIsShared ? 2 : 1), Square_Production_Bonus(Square.X, Square.Y, OldPlane, bHasGaia)) << Square.X << "," << Square.Y;
                SharedCount += bIsShared ? 1 : 0;
            }
        }
    }
    EXPECT_GT(SharedCount, 0);
    EXPECT_GT(SharedFood, 0);
}
