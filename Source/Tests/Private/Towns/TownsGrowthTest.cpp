// The whole turn of the towns in real worlds, also with what is rare in a game, as the old code played it before it was replaced: growth,
// outposts, products, enchantments, the messages about them, and what the end of the turn forgets.
// The worlds come from AddWhatIsRare(): when that changes on purpose, the expected files have to be written again.

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <optional>
#include <sstream>
#include <string>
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

#include "CITYCALC.h"
#include "NEXTTURN.h"
#include "UNITTYPE.h"
#include "WZD_o143.h"

#include "Support/ExpectedText.h"
#include "Support/Hash.h"
#include "Support/OldGame.h"
#include "Towns/TownsOldWorld.h"

namespace
{

constexpr int FinishedAgain = 3;        // building status of one that was removed and finished in the same turn
constexpr int NeitherYesNorNo = -52;    // sold_building in the first turn of a new world
constexpr int EnoughProduction = 5000;  // for every product
constexpr int NameLength = 20;          // in MSG_CityLost_Names

class FTownsGrowthTest : public TownFakes::FOldWorldTest
{
protected:
    std::string PlayTowns(const std::string & Name)
    {
        Reset_City_Area_Bitfields();
        Reset_City_Road_Connection_Bitfields();
        OldGameBridge::TakeOverGame();
        Initialize_Reports();
        g_bldg_msg_ctr = 0;
        ProtectLastTown();

        const std::vector<s_CITY> TownsBefore(_CITIES, _CITIES + _cities);
        const std::vector<s_UNIT> UnitsBefore(_UNITS, _UNITS + _units);
        const int BoomSlot = (events_table->Population_Boom_Status != 0) ? static_cast<int>(events_table->Population_Boom_Data) : ST_UNDEFINED;
        const std::string Windows = FOldGame::UseWindows([] { Apply_City_Changes(); }, {});
        const std::ptrdiff_t WindowCount = std::count(Windows.begin(), Windows.end(), '\n');
        CountRareTurns(TownsBefore, UnitsBefore, BoomSlot);
        WarningCount += static_cast<int>(WindowCount);
        for(int Slot = 0; Slot < _cities; Slot++)
        {
            if(_CITIES[Slot].owner_idx == HUMAN_PLAYER_IDX)
            {
                OldGameBridge::SynchronizeQueue(Slot);      // the module keeps no queue where the old code leaves Housing, and nobody reads it before
            }
        }
        std::ostringstream Text;
        Text << Name << " units " << _units << " towns " << _cities << " windows " << WindowCount << " " << TakeHash();

        PrepareEndOfTurn();
        OldGameBridge::ForgetRemovedBuildings();
        Text << " " << TakeHash() << "\n";
        EXPECT_TRUE(OldGameBridge::AreTownsInStep());
        return Text.str();
    }

    std::string PlayRareTowns(int World)
    {
        GiveTownsToPerson();
        AddWhatIsRare();
        OldGameBridge::SetGrandVizier((World % 2) == 0);
        if((World % 4) >= 2)
        {
            // Around every limit, with and without dead ones among them
            constexpr std::array UnitCounts = {950, 951, 980, 981, 998, 999};
            const int Round = ManyUnitsCount / static_cast<int>(2 * UnitCounts.size());
            AddUnits(UnitCounts[static_cast<size_t>(ManyUnitsCount / 2) % UnitCounts.size()]);
            if(((ManyUnitsCount + Round) % 2) != 0)     // each count with and without the Grand Vizier, too
            {
                KillSomeUnits();
                ManyWithDeadCount++;
            }
            ManyUnitsCount++;
        }
        for(int Slot = 0; Slot < _cities; Slot++)
        {
            PrepareTown(Slot);
        }
        if(Maybe(50))
        {
            MakeLastTownDisappear();
        }
        if(Maybe(50))
        {
            PutBoomBehindOneThatDisappears();
        }
        return PlayTowns("world " + std::to_string(World) + (((World % 2) == 0) ? " vizier" : ""));
    }

    int GrownCount = 0;
    int ShrunkCount = 0;
    int BuiltCount = 0;
    int NewUnitCount = 0;
    int WarningCount = 0;
    int ManyUnitsCount = 0;
    int ManyWithDeadCount = 0;
    int FinishedAgainCount = 0;
    int FinishedAgainReplacedCount = 0;
    int ForgottenCount = 0;
    int PutBackCount = 0;
    int NothingRemovedCount = 0;
    int StillSoldCount = 0;
    int NeitherCount = 0;
    int SettledCount = 0;
    int DesertedCount = 0;
    int BecameTownCount = 0;
    int LastSettledCount = 0;
    int LastDesertedCount = 0;
    int BoomBehindCount = 0;
    int EnchantedCount = 0;
    int MovedOutCount = 0;
    int LostUnitCount = 0;
    int DismissedCount = 0;

private:
    // The person has one town only, and most of the messages are about his.
    void GiveTownsToPerson()
    {
        for(int Slot = 0; Slot < _cities; Slot++)
        {
            if((_CITIES[Slot].owner_idx == NEUTRAL_PLAYER_IDX) && Maybe(40))
            {
                _CITIES[Slot].owner_idx = HUMAN_PLAYER_IDX;
            }
        }
    }

    // Their slots still count for the limits.
    void KillSomeUnits()
    {
        for(int Slot = 0; Slot < _units; Slot++)
        {
            if((_UNITS[Slot].owner_idx == NEUTRAL_PLAYER_IDX) && Maybe(10))
            {
                OldGameBridge::KillUnit(Slot, EUnitLoss::Dismissed);
            }
        }
    }

    void PrepareTown(int Slot)
    {
        s_CITY & City = _CITIES[Slot];
        // Original bug: Apply_Nightshade_Dispel() takes the number of squares for a player, and reads behind the last one when there are more.
        TOldTownField<int8_t> & Nightshade = City.enchantments[ToIndex(ECityEnchantment::Nightshade)];
        Nightshade = static_cast<int8_t>(std::min(static_cast<int>(Nightshade), NUM_PLAYERS));
        if(City.population == 0)
        {
            return;
        }
        if(Maybe(25))
        {
            City.Prod_Accu = EnoughProduction;
        }
        const int Product = City.construction;
        if((Product >= ToIndex(EBuilding::FirstUnit)) && Maybe(40))
        {
            City.Prod_Accu = EnoughProduction;
            FillTown(City);
        }
        if((Product >= ToIndex(EBuilding::Barracks)) && (Product < NUM_BUILDINGS) && Maybe(50))
        {
            City.Prod_Accu = EnoughProduction;
            City.bldg_status[Product] = bs_Removed;
            const int Replaced = bldg_data_table[Product].replace_bldg;
            if(Replaced != ST_UNDEFINED)
            {
                City.bldg_status[Replaced] = bs_Replaced;
            }
        }
    }

    // So that a new unit is one too many. Heroes stay where they are.
    void FillTown(const s_CITY & City)
    {
        const auto IsHere = [&City](const s_UNIT & Unit) { return (Unit.wx == City.wx) && (Unit.wy == City.wy) && (Unit.wp == City.wp); };
        std::ptrdiff_t Count = std::count_if(_UNITS, _UNITS + _units, IsHere);
        for(int Slot = 0; (Slot < _units) && (Count < MAX_STACK); Slot++)
        {
            s_UNIT & Unit = _UNITS[Slot];
            if((Unit.owner_idx != ST_UNDEFINED) && (Unit.Hero_Slot == ST_UNDEFINED) && !IsHere(Unit) && !IsInTown(Unit))
            {
                Unit.wx = City.wx;
                Unit.wy = City.wy;
                Unit.wp = City.wp;
                Unit.owner_idx = City.owner_idx;
                Count++;
            }
        }
    }

    static bool IsInTown(const s_UNIT & Unit)
    {
        return std::any_of(_CITIES, _CITIES + _cities,
            [&Unit](const s_CITY & City) { return (Unit.wx == City.wx) && (Unit.wy == City.wy) && (Unit.wp == City.wp); });
    }

    static std::optional<int> FindSettlers(int Race)
    {
        for(int Type = ToIndex(EUnitType::Trireme); Type < ToIndex(EUnitType::MagicSpirit); Type++)
        {
            if(((_unit_type_table[Type].Abilities & UA_CREATEOUTPOST) != 0) && (_unit_type_table[Type].race_type == Race))
            {
                return Type;
            }
        }
        return std::nullopt;
    }

    void MakeDisappear(int Slot)
    {
        s_CITY & City = _CITIES[Slot];
        const std::optional<int> Settlers = FindSettlers(City.race);
        if(!Settlers.has_value() || Maybe(40))
        {
            City.population = 0;
            City.size = 0;
            City.Pop_10s = static_cast<int16_t>(-Pick(3));
            return;
        }
        City.population = 1;
        City.size = 1;
        City.Pop_10s = 10;
        City.enchantments[ToIndex(ECityEnchantment::Pestilence)] = 0;
        City.construction = static_cast<int16_t>(ToIndex(EBuilding::FirstUnit) + *Settlers);
        City.Prod_Accu = EnoughProduction;
        _city_queues[Slot].count = 0;
        if(City.owner_idx == HUMAN_PLAYER_IDX)
        {
            OldGameBridge::SynchronizeQueue(Slot);
        }
    }

    void MakeLastTownDisappear()
    {
        MakeDisappear(_cities - 1);
    }

    void PutBoomBehindOneThatDisappears()
    {
        const int Slot = Pick(_cities - 2);
        MakeDisappear(Slot);
        events_table->Population_Boom_Status = 1;
        events_table->Population_Boom_Data = static_cast<int16_t>(Slot + 1);
        _CITIES[Slot + 1].population = static_cast<int8_t>(std::max(static_cast<int>(_CITIES[Slot + 1].population), 4));
    }

    // When the last town disappears, the old code calls its enchantments for the slot behind the last town.
    void ProtectLastTown()
    {
        constexpr int CanDisappear = 3;     // hunger, pestilence and settlers take one each
        s_CITY & Last = _CITIES[_cities - 1];
        if(Last.population > CanDisappear)
        {
            return;
        }
        for(const ECityEnchantment Enchantment : {ECityEnchantment::Consecration, ECityEnchantment::StreamOfLife, ECityEnchantment::ChaosRift,
            ECityEnchantment::GaiasBlessing, ECityEnchantment::Nightshade})
        {
            Last.enchantments[ToIndex(Enchantment)] = 0;
        }
    }

    // Before the end of the turn: what a person or a spell has removed meanwhile, and every value of sold_building for every owner
    void PrepareEndOfTurn()
    {
        for(int Slot = 0; Slot < _cities; Slot++)
        {
            s_CITY & City = _CITIES[Slot];
            constexpr std::array Sold = {ST_FALSE, ST_TRUE, NeitherYesNorNo};
            City.sold_building = static_cast<int8_t>(Sold[static_cast<size_t>(Pick(static_cast<int>(Sold.size())))]);
            for(int Building = 0; Building < NUM_BUILDINGS; Building++)
            {
                const int Status = City.bldg_status[Building];
                const int Replaced = bldg_data_table[Building].replace_bldg;
                if(((Status == bs_Built) && Maybe(5)) || ((Building == 0) && Maybe(5)))
                {
                    City.bldg_status[Building] = bs_Removed;
                }
                if((City.bldg_status[Building] == FinishedAgain) && (Replaced != ST_UNDEFINED) && (City.bldg_status[Replaced] == bs_Replaced))
                {
                    FinishedAgainReplacedCount++;
                }
                if(City.bldg_status[Building] == bs_Removed)
                {
                    ForgottenCount++;
                    PutBackCount += (Replaced != ST_UNDEFINED) ? 1 : 0;
                    NothingRemovedCount += (Building == 0) ? 1 : 0;
                }
            }
            StillSoldCount += ((City.owner_idx != _current_player_idx) && (City.sold_building == ST_TRUE)) ? 1 : 0;
            NeitherCount += ((City.owner_idx != _current_player_idx) && (City.sold_building == NeitherYesNorNo)) ? 1 : 0;
        }
    }

    // Counts only, so that everything else can change without this
    void CountRareTurns(const std::vector<s_CITY> & TownsBefore, const std::vector<s_UNIT> & UnitsBefore, int BoomSlot)
    {
        GrownCount += MSG_CityGrowth_Count;
        ShrunkCount += MSG_CityDeath_Count;
        BecameTownCount += MSG_CityGained_Count;
        BuiltCount += g_bldg_msg_ctr;
        NewUnitCount += _units - static_cast<int>(UnitsBefore.size());
        LostUnitCount += msg_unit_lost_ctr;
        for(size_t Slot = 0; Slot < TownsBefore.size(); Slot++)
        {
            const s_CITY & Before = TownsBefore[Slot];
            const s_CITY * const After = std::find_if(_CITIES, _CITIES + _cities,
                [&Before](const s_CITY & City) { return (City.wx == Before.wx) && (City.wy == Before.wy) && (City.wp == Before.wp); });
            const bool bIsGone = (After == _CITIES + _cities);
            const bool bIsLast = (Slot + 1 == TownsBefore.size());
            if(bIsGone)
            {
                const bool bWasOutpost = (Before.population == 0);
                (bWasOutpost ? DesertedCount : SettledCount)++;
                if(bIsLast)
                {
                    (bWasOutpost ? LastDesertedCount : LastSettledCount)++;
                }
                BoomBehindCount += (static_cast<int>(Slot) < BoomSlot) ? 1 : 0;
                continue;
            }
            for(int Building = 0; Building < NUM_BUILDINGS; Building++)
            {
                FinishedAgainCount += ((After->bldg_status[Building] == FinishedAgain) && (Before.bldg_status[Building] != FinishedAgain)) ? 1 : 0;
            }
            for(const ECityEnchantment Enchantment : {ECityEnchantment::Consecration, ECityEnchantment::StreamOfLife, ECityEnchantment::ChaosRift,
                ECityEnchantment::GaiasBlessing, ECityEnchantment::Nightshade})
            {
                EnchantedCount += (Before.enchantments[ToIndex(Enchantment)] > 0) ? 1 : 0;
            }
        }
        for(size_t Slot = 0; Slot < UnitsBefore.size(); Slot++)
        {
            const s_UNIT & Before = UnitsBefore[Slot];
            const s_UNIT & After = _UNITS[Slot];
            if(Before.owner_idx == ST_UNDEFINED)
            {
                continue;
            }
            if(After.owner_idx == ST_UNDEFINED)
            {
                DismissedCount++;
            }
            else if((After.wx != Before.wx) || (After.wy != Before.wy) || (After.wp != Before.wp))
            {
                MovedOutCount++;
            }
        }
    }

    // Everything the turn can change: the save with the queues, the random number, and what the person is told
    static std::string TakeHash()
    {
        std::ostringstream Text;
        Text << FOldGame::DescribeWorld();
        const auto Add = [&Text](const char * Name, int Count, const auto & Describe)
        {
            Text << Name << " " << Count << ":";
            for(int Index = 0; Index < Count; Index++)
            {
                Text << " ";
                Describe(Index);
            }
            Text << "\n";
        };
        Add("grown", MSG_CityGrowth_Count, [&Text](int Index) { Text << static_cast<int>(MSG_CityGrowth_Array[Index]); });
        Add("shrunk", MSG_CityDeath_Count, [&Text](int Index) { Text << static_cast<int>(MSG_CityDeath_Array[Index]); });
        Add("gained", MSG_CityGained_Count, [&Text](int Index) { Text << static_cast<int>(MSG_CityGained_Array[Index]); });
        Add("lost", MSG_CityLost_Count, [&Text](int Index) { Text << &MSG_CityLost_Names[Index * NameLength]; });
        Add("built", g_bldg_msg_ctr, [&Text](int Index)
        {
            Text << static_cast<int>(MSG_Building_Complete[Index].city_idx) << "/" << MSG_Building_Complete[Index].bldg_type_idx;
        });
        Add("buildings lost", MSG_BldLost_Count, [&Text](int Index)
        {
            Text << static_cast<int>(MSG_BldLost_Array[Index].city_idx) << "/" << MSG_BldLost_Array[Index].bldg_type_idx;
        });
        Add("units lost", msg_unit_lost_ctr, [&Text](int Index)
        {
            Text << msg_unit_lost[Index].Unit_Type << "/" << static_cast<int>(msg_unit_lost[Index].Cause);
        });
        Add("units killed", MSG_UnitKilled_Count, [&Text](int Index)
        {
            const s_MSG_UNIT_KILLED & Killed = MSG_UnitKilled_Array[Index];
            Text << Killed.Unit_Type << "/" << static_cast<int>(Killed.City) << "/" << static_cast<int>(Killed.Spell);
        });
        Add("unit enchantments", MSG_UEsLost_Count, [&Text](int Index) { Text << static_cast<int>(MSG_UEsLost_Array[Index]); });
        Add("town enchantments", MSG_CEsLost_Count, [&Text](int Index) { Text << static_cast<int>(MSG_CEsLost_Array[Index]); });
        for(int Slot = 0; Slot < _cities; Slot++)
        {
            const s_CITY_QUEUE & Queue = _city_queues[Slot];
            Add("queue", Queue.count, [&Text, &Queue](int Index) { Text << static_cast<int>(Queue.products[Index]); });
        }
        const std::string All = Text.str();
        return ToHex(HashBytes(All.data(), All.size()));
    }


};

} // namespace


TEST_P(FTownsGrowthTest, IsAsTheOldCodeHadIt)
{
    SKIP_WITHOUT_OLD_GAME();
    constexpr int TurnCount = 60;
    constexpr int TurnsPerRecording = 5;
    constexpr int RareWorldCount = 8;

    FOldGame::StartNewWorld(static_cast<uint32_t>(GetParam()));
    std::ostringstream Text;
    for(int Turn = 1; Turn <= TurnCount; Turn++)
    {
        if((Turn % TurnsPerRecording) == 0)
        {
            SCOPED_TRACE("turn " + std::to_string(Turn));
            const auto Restore = []
            {
                FOldGame::RestoreSnapshot();
                OldGameBridge::SetGrandVizier(false);
                Reset_City_Area_Bitfields();
                Initialize_Reports();
                g_bldg_msg_ctr = 0;
            };
            FOldGame::TakeSnapshot();
            Text << "turn " << Turn << "\n" << PlayTowns("as it is");
            Restore();
            for(int World = 0; World < RareWorldCount; World++)
            {
                SCOPED_TRACE("world " + std::to_string(World));
                Text << PlayRareTowns(World);
                Restore();
            }
        }
        FOldGame::PlayTurn();
    }
    CheckExpectedText("TownsGrowth" + std::to_string(GetParam()), Text.str());

    const auto ExpectSome = [](const char * Name, int Count, int Least)
    {
        RecordProperty(Name, Count);
        EXPECT_GE(Count, Least) << Name;
    };
    ExpectSome("grown", GrownCount, 1);
    ExpectSome("shrunk", ShrunkCount, 1);
    ExpectSome("built", BuiltCount, 1);
    ExpectSome("new units", NewUnitCount, 1);
    ExpectSome("warnings", WarningCount, 1);
    ExpectSome("many units", ManyUnitsCount, 1);
    ExpectSome("many units with dead ones", ManyWithDeadCount, 1);
    ExpectSome("finished again", FinishedAgainCount, 1);
    ExpectSome("finished again and has replaced one", FinishedAgainReplacedCount, 1);
    ExpectSome("forgotten", ForgottenCount, 1);
    ExpectSome("put back", PutBackCount, 1);
    ExpectSome("building 0", NothingRemovedCount, 1);
    ExpectSome("others have sold", StillSoldCount, 1);
    ExpectSome("others neither yes nor no", NeitherCount, 1);
    ExpectSome("settled", SettledCount, 1);
    ExpectSome("deserted", DesertedCount, 1);
    ExpectSome("became a town", BecameTownCount, 1);
    ExpectSome("last one settled", LastSettledCount, 1);
    ExpectSome("last one deserted", LastDesertedCount, 1);
    ExpectSome("boom behind one that disappears", BoomBehindCount, 1);
    ExpectSome("enchantments", EnchantedCount, 1);
    ExpectSome("units moved out", MovedOutCount, 1);
    ExpectSome("units of the person lost", LostUnitCount, 1);
    ExpectSome("units gone", DismissedCount, 1);
}

INSTANTIATE_TEST_SUITE_P(Seeds, FTownsGrowthTest, testing::Values(12345, 777, 42));
