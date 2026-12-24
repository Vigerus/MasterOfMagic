#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <string>

#include <gtest/gtest.h>

#include "GameIds.h"
#include "ISession.h"
#include "IUnits.h"
#include "OldGameBridge.h"
#include "OldGameBridgeHelpers.h"
#include "OldGameHeroes.h"
#include "OldGameItems.h"
#include "OldGameUnits.h"
#include "UnitTypes.h"

#include "MOM_DAT.h"
#include "MOX_DAT.h"
#include "MOX_DEF.h"
#include "stu_compat.h"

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

int16_t AddHero(int16_t Player, int HeroType)
{
    OldGameBridge::HireHero(Player, HeroType);
    OldGameBridge::SetHeroGone(Player, HeroType);
    return static_cast<int16_t>(_units - 1);
}

int16_t GiveItem(int16_t UnitSlot, int ItemSlot)
{
    const s_UNIT & Unit = _UNITS[UnitSlot];
    const int16_t Item = OldGameBridge::MakeItem(0, Unit.owner_idx, 0);
    EXPECT_NE(Item, ST_UNDEFINED);
    _players[Unit.owner_idx].Heroes[Unit.Hero_Slot].Items[ItemSlot] = Item;
    return Item;
}

bool DoesItemExist(int16_t Item)
{
    return OldGameBridge::ToItemId(Item).IsValid() && (_ITEMS[Item].cost > 0);
}

// He has reached level 3, and Warlord gives him one more.
struct FLostHero
{
    static constexpr int Experience = 130;

    FLostHero(int16_t InPlayer, int InType)
        : Player(InPlayer), HeroType(InType), Slot(AddHero(InPlayer, InType)), Gear(_players[InPlayer].Heroes[_UNITS[Slot].Hero_Slot])
        , Items({GiveItem(Slot, 0), GiveItem(Slot, 2)}), Id(OldGameBridge::ToUnitId(Slot))
    {
        Gear.name.Set("Torin");
        _UNITS[Slot].XP = Experience;
        _UNITS[Slot].Level = 4;
        if(Player == Person)
        {
            stu_strcpy(hero_names_table[HeroType].name, "Nobody");
            hero_names_table[HeroType].experience_points = 1;
        }
    }

    void ExpectLost(EUnitLoss Loss) const
    {
        const bool bIsChosen = (HeroType == ToIndex(EUnitType::HeroChosen));
        const bool bIsGone = (Loss == EUnitLoss::Destroyed) && !bIsChosen;
        const s_UNIT & Unit = _UNITS[Slot];
        EXPECT_EQ(Unit.owner_idx, ST_UNDEFINED);
        EXPECT_EQ(Unit.wp, ST_UNDEFINED);
        EXPECT_EQ(Unit.Finished, ST_TRUE);
        EXPECT_EQ(Unit.type, HeroType);
        EXPECT_EQ(Unit.Level, 3);
        EXPECT_EQ(Unit.XP, Experience);
        EXPECT_FALSE(OldGameBridge::ToUnitId(Slot).IsValid());
        EXPECT_EQ(OldGameBridge::GetSession().GetUnits().Find(Id), nullptr);

        EXPECT_EQ(Gear.unit_idx, ST_UNDEFINED);
        EXPECT_TRUE(std::all_of(std::begin(Gear.Items), std::end(Gear.Items), [](int16_t Item) { return Item == ST_UNDEFINED; }));
        for(const int16_t Item : Items)
        {
            EXPECT_EQ(DoesItemExist(Item), (Loss != EUnitLoss::Dismissed) && !bIsChosen);
        }
        EXPECT_EQ(_HEROES2[Player]->heroes[HeroType].Level, bIsGone ? -20 : 3);
        if(Player == Person)
        {
            EXPECT_STREQ(hero_names_table[HeroType].name, bIsGone ? "Nobody" : "Torin");
            EXPECT_EQ(hero_names_table[HeroType].experience_points, bIsGone ? 1 : Experience);
        }
        ExpectAllInStep();
    }

    int16_t Player;
    int HeroType;
    int16_t Slot;
    s_OWNED_HERO & Gear;
    std::array<int16_t, 2> Items;
    FUnitId Id;
};

constexpr std::array AllLosses = {EUnitLoss::Killed, EUnitLoss::Dismissed, EUnitLoss::Destroyed};
constexpr std::array HeroTypes = {int{Type}, ToIndex(EUnitType::HeroChosen)};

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


TEST(FOldGameHeroes, EveryKindOfLoss)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(4711);
    for(const int16_t Player : {Person, Computer})
    {
        for(const int HeroType : HeroTypes)
        {
            for(const EUnitLoss Loss : AllLosses)
            {
                SCOPED_TRACE("player " + std::to_string(Player) + " type " + std::to_string(HeroType) + " loss " + std::to_string(static_cast<int>(Loss)));
                const FLostHero Hero(Player, HeroType);
                OldGameBridge::KillUnit(Hero.Slot, Loss);
                Hero.ExpectLost(Loss);
            }
        }
    }
}


// The battle has taken him from the map, and only the module knows whose he is.
TEST(FOldGameHeroes, ARecalledOneIsLost)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(4711);
    constexpr int8_t Recalled = 100;
    for(const int16_t Player : {Person, Computer})
    {
        for(const int HeroType : HeroTypes)
        {
            for(const EUnitLoss Loss : AllLosses)
            {
                SCOPED_TRACE("player " + std::to_string(Player) + " type " + std::to_string(HeroType) + " loss " + std::to_string(static_cast<int>(Loss)));
                const FLostHero Hero(Player, HeroType);
                _UNITS[Hero.Slot].XP = 60;
                _UNITS[Hero.Slot].owner_idx = Recalled;
                _UNITS[Hero.Slot].XP = FLostHero::Experience;       // what he has learned in the battle
                OldGameBridge::KillUnit(Hero.Slot, Loss);
                Hero.ExpectLost(Loss);
            }
        }
    }
}


// The slot of his gear may belong to another hero by then.
TEST(FOldGameHeroes, NobodyDiesTwice)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(4711);
    const FLostHero First(Person, Type);
    OldGameBridge::KillUnit(First.Slot, EUnitLoss::Killed);
    const int16_t Second = AddHero(Person, Type + 1);
    ASSERT_EQ(_UNITS[Second].Hero_Slot, _UNITS[First.Slot].Hero_Slot);
    const int16_t Item = GiveItem(Second, 0);

    _UNITS[First.Slot].XP = 2000;
    OldGameBridge::KillUnit(First.Slot, EUnitLoss::Dismissed);
    EXPECT_EQ(_UNITS[First.Slot].XP, 2000);
    EXPECT_EQ(_HEROES2[Person]->heroes[Type].Level, 3);
    EXPECT_EQ(GetGearOfLast().unit_idx, Second);
    EXPECT_EQ(GetGearOfLast().Items[0], Item);
    EXPECT_TRUE(DoesItemExist(Item));
    ExpectAllInStep();
}


// Original bug: Spells130 writes 0 into the slots of a hero whose items are lost, and The Chosen takes item 0 with him.
TEST(FOldGameHeroes, TheChosenTakesTheFirstItemWithHim)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(4711);
    const int16_t First = OldGameBridge::MakeItem(0, Person, 0);
    ASSERT_EQ(First, 0);
    for(const int HeroType : HeroTypes)
    {
        const int16_t Slot = AddHero(Person, HeroType);
        s_OWNED_HERO & Gear = _players[Person].Heroes[_UNITS[Slot].Hero_Slot];
        for(TOldUnitField<int16_t> & Item : Gear.Items)
        {
            Item = 0;
        }
        EXPECT_TRUE(DoesItemExist(First));
        OldGameBridge::KillUnit(Slot, EUnitLoss::Killed);
        EXPECT_EQ(DoesItemExist(First), HeroType == Type);
        EXPECT_EQ(Gear.Items[1], ST_UNDEFINED);
        ExpectAllInStep();
    }
}
