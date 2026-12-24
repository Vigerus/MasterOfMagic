// Units against the old functions that look for units on a square, on real worlds and with units moved together.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <iterator>
#include <memory>
#include <random>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "IHeroes.h"
#include "IItems.h"
#include "IUnits.h"
#include "IWizards.h"
#include "OldGameBridge.h"
#include "RandomGenerator.h"

#include "MOM_DAT.h"
#include "MOX_DAT.h"
#include "MOX_DEF.h"

#include "CITYCALC.h"
#include "WZD_o059.h"

#include "Support/OldGame.h"

namespace
{

template<typename T>
std::vector<char> CopyBytes(const T * Data, size_t Count)
{
    const char * Bytes = reinterpret_cast<const char *>(Data);
    return std::vector<char>(Bytes, Bytes + (Count * sizeof(T)));
}


template<typename T>
void RestoreBytes(const std::vector<char> & Bytes, T * Data)
{
    std::memcpy(static_cast<void *>(Data), Bytes.data(), Bytes.size());
}


// The new module, filled from the old world
struct FNewUnits
{
    static const FUnitTypeTable & GetUnitTypes()
    {
        static const FUnitTypeTable UnitTypes = OldGameBridge::MakeUnitTypeTable();
        return UnitTypes;
    }

    const std::unique_ptr<IWizards> Wizards = OldGameBridge::CreateWizards();
    const std::unique_ptr<IHeroes> Heroes = OldGameBridge::CreateHeroes();
    const std::unique_ptr<IItems> Items = OldGameBridge::CreateItems();
    const std::unique_ptr<IRandom> Generator = OldGameBridge::CreateRandom();
    FIdGenerator Ids;
    FGameEvents Events;
    const std::unique_ptr<IUnits> Units = CreateUnits(GetUnitTypes(), *Wizards, *Heroes, *Items, *Generator, Ids, Events, OldGameBridge::ReadUnits());
};


FUnitId ToUnitId(int Slot)
{
    return FUnitId(static_cast<uint32_t>(Slot + 1));
}


std::vector<FUnitId> ToUnitIds(const int16_t * Slots, int Count)
{
    std::vector<FUnitId> Result;
    std::transform(Slots, Slots + Count, std::back_inserter(Result), ToUnitId);
    return Result;
}


class FUnitsAgainstOldGame : public testing::TestWithParam<int>
{
protected:
    // 0 to Count - 1. Not the generator of the game, which must stay as it is.
    int Pick(int Count) { return static_cast<int>(Dice() % static_cast<uint32_t>(Count)); }
    bool Maybe(int Percent) { return Pick(100) < Percent; }

    static int CountUnitsAt(int X, int Y)
    {
        return static_cast<int>(std::count_if(_UNITS, _UNITS + _units, [X, Y](const s_UNIT & Unit) { return (Unit.wx == X) && (Unit.wy == Y); }));
    }

    // Puts units on the squares of others, sometimes in towers and on the other plane. The old code has no room for more than 9 on a square.
    void MoveTogether()
    {
        for(int Slot = 0; Slot < _units; Slot++)
        {
            s_UNIT & Unit = _UNITS[Slot];
            while(CountUnitsAt(Unit.wx, Unit.wy) > MAX_STACK)
            {
                Unit.wx = static_cast<int8_t>(Pick(WORLD_WIDTH));
                Unit.wy = static_cast<int8_t>(Pick(WORLD_HEIGHT));
            }
        }
        for(int Slot = 0; Slot < _units; Slot++)
        {
            s_UNIT & Unit = _UNITS[Slot];
            const s_UNIT & Other = _UNITS[Pick(std::min<int>(_units, 25))];
            if((CountUnitsAt(Other.wx, Other.wy) < MAX_STACK) && ((Unit.owner_idx == Other.owner_idx) || Maybe(5)))
            {
                Unit.wx = Other.wx;
                Unit.wy = Other.wy;
                Unit.wp = Maybe(90) ? Other.wp : static_cast<int8_t>(1 - Other.wp);
            }
            Unit.in_tower = Maybe(10) ? ST_TRUE : ST_FALSE;
        }
    }

    void CompareSquares();

    std::mt19937 Dice{static_cast<uint32_t>(GetParam())};
};


void FUnitsAgainstOldGame::CompareSquares()
{
    const FNewUnits New;
    std::vector<int16_t> Troops(NUM_UNITS);
    int16_t Count = 0;
    const auto Filter = [&New](std::vector<FUnitId> Ids, const std::function<bool(const FUnit &)> & Condition)
    {
        std::erase_if(Ids, [&](FUnitId Id) { return !Condition(*New.Units->Find(Id)); });
        return Ids;
    };
    for(int Slot = 0; Slot < _units; Slot += 3)
    {
        const s_UNIT & Unit = _UNITS[Slot];
        for(int16_t Plane = 0; Plane < NUM_PLANES; Plane++)
        {
            const FMapPosition Position = {{Unit.wx, Unit.wy}, static_cast<EPlane>(Plane)};
            const FWizardId Owner = OldGameBridge::ToWizardId(Unit.owner_idx);
            const std::vector<FUnitId> All = New.Units->GetAt(Position);

            Player_Army_At_Square(Unit.wx, Unit.wy, Plane, Unit.owner_idx, &Count, Troops.data());
            ASSERT_EQ(New.Units->CountAt(Position, Owner), Count);
            ASSERT_EQ(Filter(All, [&](const FUnit & Found) { return Found.Owner == Owner; }), ToUnitIds(Troops.data(), Count));
            Enemy_Army_At_Square(Unit.wx, Unit.wy, Plane, Unit.owner_idx, &Count, Troops.data());
            ASSERT_EQ(Filter(All, [&](const FUnit & Found) { return Found.Owner != Owner; }), ToUnitIds(Troops.data(), Count));
            Army_At_Square_2(Unit.wx, Unit.wy, Plane, &Count, Troops.data());
            ASSERT_EQ(std::vector(All.begin(), All.begin() + std::min<std::ptrdiff_t>(std::ssize(All), MAX_STACK)), ToUnitIds(Troops.data(), Count));

            const std::vector<FUnitId> OnPlane = Filter(All, [&](const FUnit & Found) { return Found.Position == Position; });
            Army_At_Square_1(Unit.wx, Unit.wy, Plane, &Count, Troops.data());
            ASSERT_EQ(OnPlane, ToUnitIds(Troops.data(), Count));
            Army_At_Square_3(Unit.wx, Unit.wy, Plane, &Count, Troops.data());
            ASSERT_EQ(OnPlane, ToUnitIds(Troops.data(), Count));
        }
    }
}


} // namespace


TEST_P(FUnitsAgainstOldGame, EveryTurn)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(static_cast<uint32_t>(GetParam()));
    for(int Turn = 1; Turn <= 60; Turn++)
    {
        SCOPED_TRACE("turn " + std::to_string(Turn));
        // Restoring numbers the items anew, so they get these numbers before anything is read.
        OldGameBridge::TakeOverGame();
        CompareSquares();
        const std::vector<char> Before = CopyBytes(_UNITS, NUM_UNITS);
        MoveTogether();
        CompareSquares();
        RestoreBytes(Before, _UNITS);
        OldGameBridge::TakeOverGame();
        if(HasFailure())
        {
            return;
        }
        FOldGame::PlayTurn();
    }
}

INSTANTIATE_TEST_SUITE_P(Seeds, FUnitsAgainstOldGame, testing::Values(12345, 777, 42));
