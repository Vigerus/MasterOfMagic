#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <string>

#include <gtest/gtest.h>

#include "OldGameBridge.h"
#include "OldGameHeroes.h"
#include "OldGameItems.h"
#include "OldGameUnits.h"

#include "MOM_DAT.h"
#include "MOX_DAT.h"
#include "MOX_DEF.h"

#include "CITYCALC.h"
#include "Spells130.h"

#include "Support/OldGame.h"

namespace
{

constexpr int16_t Person = 0;
constexpr int16_t Computer = 1;
constexpr int16_t Type = 7;

// The one in NAMES.LBX
std::string GetFirstName(int Player)
{
    return OldGameBridge::MakeHeroTypeTable()[Type].Names[static_cast<size_t>(Player)];
}

const s_OWNED_HERO & GetGearOfLast()
{
    const s_UNIT & Unit = _UNITS[_units - 1];
    return _players[Unit.owner_idx].Heroes[Unit.Hero_Slot];
}

std::string GetNameOfLast()
{
    return static_cast<const char *>(GetGearOfLast().name);
}

void ExpectAllInStep()
{
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());
    EXPECT_TRUE(OldGameBridge::AreHeroesInStep());
    EXPECT_TRUE(OldGameBridge::AreItemsInStep());
}

// Slot and gear as an earlier unit and an earlier hero have left them
void LeaveTraces(int Player, int HeroSlot)
{
    s_UNIT & Free = _UNITS[_units];
    Free.Rd_From_X = 17;
    Free.Rd_From_Y = 23;
    Free.Damage = 5;
    Free.enchantments = UE_BLESS;
    s_OWNED_HERO & Gear = _players[Player].Heroes[HeroSlot];
    char Name[LEN_HERO_NAME];
    std::fill(std::begin(Name), std::end(Name), 'x');
    Gear.name.SetBytes(Name);
    Gear.Items[1] = 3;
}

void ExpectNewHeroAtFortress(int Player, int HeroSlot, int CountBefore)
{
    ASSERT_EQ(_units, CountBefore + 1);
    const s_UNIT & Unit = _UNITS[_units - 1];
    EXPECT_EQ(Unit.type, Type);
    EXPECT_EQ(Unit.owner_idx, Player);
    EXPECT_EQ(Unit.wx, _FORTRESSES[Player].wx);
    EXPECT_EQ(Unit.wy, _FORTRESSES[Player].wy);
    EXPECT_EQ(Unit.wp, _FORTRESSES[Player].wp);
    EXPECT_EQ(Unit.Finished, ST_FALSE);
    EXPECT_GT(Unit.moves2_max, 0);
    EXPECT_EQ(Unit.moves2, Unit.moves2_max);
    EXPECT_EQ(Unit.Damage, 0);
    EXPECT_EQ(Unit.enchantments, 0u);
    EXPECT_EQ(Unit.Rd_From_X, 17);
    EXPECT_EQ(Unit.Rd_From_Y, 23);
    ASSERT_EQ(Unit.Hero_Slot, HeroSlot);

    const s_OWNED_HERO & Gear = GetGearOfLast();
    EXPECT_EQ(Gear.unit_idx, _units - 1);
    for(const TOldUnitField<int16_t> & Item : Gear.Items)
    {
        EXPECT_EQ(Item, ST_UNDEFINED);
    }
    std::array<int16_t, NUM_HERO_ITEMS> SlotTypes = {};
    Hero_Slot_Types(Type, SlotTypes.data());
    EXPECT_TRUE(std::equal(SlotTypes.begin(), SlotTypes.end(), std::begin(Gear.Item_Slots)));
}

// Somebody else's, who are no heroes
void FillUnitTable(int Player, int Count)
{
    while(_units < Count)
    {
        ASSERT_TRUE(OldGameBridge::CreateUnitWithoutLimit(EUnitType::MagicSpirit, Player, 5, 6, 0));
    }
}

} // namespace


// Hired, killed and hired again: _HEROES2 and the module stay the same, with what the old code left in the window.
TEST(FOldGameHeroes, FollowTheOldCode)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(4711);
    ASSERT_TRUE(OldGameBridge::AreHeroesInStep());

    for(const int16_t Player : {Person, Computer})
    {
        const s_HERO & Hero = _HEROES2[Player]->heroes[Type];
        OldGameBridge::HireHero(Player, Type);
        OldGameBridge::SetHeroGone(Player, Type);
        EXPECT_EQ(Hero.Level, -20);
        EXPECT_TRUE(OldGameBridge::AreHeroesInStep());

        const int16_t Unit = static_cast<int16_t>(_units - 1);
        const std::string Name(_players[Player].Heroes[_UNITS[Unit].Hero_Slot].name);
        _UNITS[Unit].XP = 1000;
        OldGameBridge::KillUnit(Unit, EUnitLoss::Killed);
        EXPECT_EQ(Hero.Level, 8);           // positive: he offers himself again
        EXPECT_EQ(OldGameBridge::CountDeadHeroes(Player), 0);
        EXPECT_TRUE(OldGameBridge::AreHeroesInStep());
        if(Player == Person)
        {
            EXPECT_EQ(hero_names_table[Type].name, Name);
            EXPECT_EQ(hero_names_table[Type].experience_points, 1000);
        }

        OldGameBridge::HireHero(Player, Type);
        EXPECT_EQ(Hero.Level, HL_GRANDLORD);
        EXPECT_EQ(_UNITS[_units - 1].Level, HL_GRANDLORD);
        OldGameBridge::KillUnit(_units - 1, EUnitLoss::Destroyed);
        EXPECT_EQ(Hero.Level, -20);
        EXPECT_TRUE(OldGameBridge::AreHeroesInStep());
    }
}


TEST(FOldGameHeroes, AreNoticedWhenTheyDiffer)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(4711);
    _HEROES2_writable[Computer]->heroes[Type].Level = 3;
    EXPECT_FALSE(OldGameBridge::AreHeroesInStep());
    OldGameBridge::TakeOverGame();
    EXPECT_TRUE(OldGameBridge::AreHeroesInStep());
}


TEST(FOldGameHeroes, HiredHeroIsTheLastUnit)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(4711);
    for(const int16_t Player : {Person, Computer})
    {
        _players[Player].warlord = 1;                                   // only counts from the next turn on
        OldGameBridge::SetHeroLost(Player, Type, HL_DEMIGOD, 1000, "Torin");
        LeaveTraces(Player, 0);
        const int CountBefore = _units;
        OldGameBridge::HireHero(Player, Type);

        ExpectNewHeroAtFortress(Player, 0, CountBefore);
        EXPECT_EQ(_UNITS[_units - 1].Level, HL_GRANDLORD);
        EXPECT_EQ(_UNITS[_units - 1].XP, TBL_Experience[HL_GRANDLORD]);
        EXPECT_EQ(GetNameOfLast(), GetFirstName(Player));               // not the one he was given
        EXPECT_EQ(static_cast<const char *>(GetGearOfLast().name)[LEN_HERO_NAME - 1], 'x');
        EXPECT_EQ(_HEROES2[Player]->heroes[Type].Level, HL_GRANDLORD);  // free until he is accepted
        ExpectAllInStep();
    }
}


TEST(FOldGameHeroes, HeroIsBroughtBackWithHisExperience)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(4711);
    for(const int16_t Player : {Person, Computer})
    {
        _players[Player].warlord = 1;
        OldGameBridge::SetHeroLost(Player, Type, -3, 250, "Torin");
        ASSERT_EQ(OldGameBridge::CountDeadHeroes(Player), 1);
        LeaveTraces(Player, 0);
        const int CountBefore = _units;
        OldGameBridge::ResurrectHero(Player, Type);

        ExpectNewHeroAtFortress(Player, 0, CountBefore);
        // The computer player gets the level he had, without Warlord.
        EXPECT_EQ(_UNITS[_units - 1].Level, (Player == Person) ? 5 : 2);
        EXPECT_EQ(_UNITS[_units - 1].XP, (Player == Person) ? 250 : TBL_Experience[2]);
        EXPECT_EQ(GetNameOfLast(), (Player == Person) ? "Torin" : GetFirstName(Player));
        EXPECT_EQ(_HEROES2[Player]->heroes[Type].Level, -20);
        ExpectAllInStep();
    }
}


TEST(FOldGameHeroes, NobodyComesWithoutAFreeSlot)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(4711);
    for(int Slot = 0; Slot < NUM_HERO_SLOTS; Slot++)
    {
        ASSERT_EQ(OldGameBridge::FindFreeHeroSlot(Person), Slot);
        OldGameBridge::HireHero(Person, Slot);
        OldGameBridge::SetHeroGone(Person, Slot);
    }
    EXPECT_EQ(OldGameBridge::FindFreeHeroSlot(Person), ST_UNDEFINED);
    EXPECT_EQ(OldGameBridge::FindFreeHeroSlot(Computer), 0);

    const int CountBefore = _units;
    OldGameBridge::HireHero(Person, Type);
    EXPECT_EQ(_units, CountBefore);
    EXPECT_EQ(_UNITS[_units - 1].type, NUM_HERO_SLOTS - 1);
    OldGameBridge::SetHeroLost(Person, Type, -3, 250, "Torin");
    OldGameBridge::ResurrectHero(Person, Type);
    EXPECT_EQ(_units, CountBefore);
    EXPECT_EQ(OldGameBridge::CountDeadHeroes(Person), 1);
    ExpectAllInStep();

    OldGameBridge::KillUnit(_units - 3, EUnitLoss::Killed);
    EXPECT_EQ(OldGameBridge::FindFreeHeroSlot(Person), NUM_HERO_SLOTS - 3);
}


// Original bug, see MakeLastUnitAHero()
TEST(FOldGameHeroes, WithoutRoomTheLastUnitBecomesTheHero)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(4711);
    constexpr int FullForComputer = 951;
    constexpr int FullForAll = 981;
    const auto ExpectLastUnit = [](int Player, int Count, int Level)
    {
        EXPECT_EQ(_units, Count);
        const s_UNIT & Unit = _UNITS[_units - 1];
        EXPECT_EQ(Unit.type, ToIndex(EUnitType::MagicSpirit));
        EXPECT_EQ(Unit.wx, 5);
        EXPECT_EQ(Unit.Finished, ST_FALSE);
        EXPECT_EQ(Unit.moves2, Unit.moves2_max);
        EXPECT_EQ(Unit.Level, Level);
        EXPECT_EQ(Unit.XP, TBL_Experience[Level]);
        ASSERT_EQ(Unit.Hero_Slot, 0);
        EXPECT_EQ(GetGearOfLast().unit_idx, _units - 1);
        EXPECT_EQ(GetGearOfLast().Items[1], ST_UNDEFINED);
        EXPECT_EQ(GetNameOfLast(), GetFirstName(Player));
        ExpectAllInStep();
    };

    FillUnitTable(Computer, FullForComputer);
    OldGameBridge::SetHeroLost(Computer, Type, -3, 250, "Torin");
    LeaveTraces(Computer, 0);
    OldGameBridge::ResurrectHero(Computer, Type);
    ExpectLastUnit(Computer, FullForComputer, 2);

    FillUnitTable(Person, FullForAll);
    OldGameBridge::SetHeroLost(Person, Type, HL_DEMIGOD, 1000, "Torin");
    LeaveTraces(Person, 0);
    OldGameBridge::HireHero(Person, Type);
    ExpectLastUnit(Person, FullForAll, HL_GRANDLORD);
}
