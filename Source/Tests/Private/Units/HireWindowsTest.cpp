// What a person sees when mercenaries or a hero offer themselves: every picture, and gold, new units and the world afterwards, as the old code had it.

#include <algorithm>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "OldGameBridge.h"
#include "OldGameItems.h"
#include "OldGameUnits.h"

#include "MOM_DAT.h"
#include "MOX_DAT.h"
#include "MOX_DEF.h"
#include "STU_DBG.h"
#include "STU_GARB.h"
#include "UNITTYPE.h"
#include "random.h"

#include "NEXTTURN.h"

#include "HireWindows.h"
#include "Support/ExpectedText.h"
#include "Support/OldGame.h"

using namespace HireWindows;

namespace
{

constexpr FInput Buy{0, 270, 143};
constexpr FInput RejectItem{0, 270, 162};
constexpr FInput FirstVaultSlot{0, 78, 181};      // the first click only closes the description
constexpr FInput Ok{'O'};

struct FOffer
{
    std::string Name;
    int16_t * Trigger = nullptr;
    std::vector<FInput> Inputs;
    bool bIsCharismatic = false;
    bool bIsFortressFull = false;
    bool bIsTooExpensive = false;
};

// The first cost of mercenaries is compared with garbage. With this seed it is not in their way.
uint32_t FindHarmlessGarbage()
{
    for(uint32_t Seed = 1;; Seed++)
    {
        Set_Stack_Garbage_Seed(Seed);
        if(Stack_Garbage() <= 0)
        {
            return Seed;
        }
    }
}

void FillFortress()
{
    for(int Slot = 0; Slot < MAX_STACK; Slot++)
    {
        s_UNIT & Unit = _UNITS[Slot];
        Unit.owner_idx = Person;
        Unit.wx = _FORTRESSES[Person].wx;
        Unit.wy = _FORTRESSES[Person].wy;
        Unit.wp = _FORTRESSES[Person].wp;
    }
}

std::string PlayOffer(const FOffer & Offer)
{
    _turn = 100;
    _players[Person].charismatic = Offer.bIsCharismatic ? 1 : 0;
    for(int Player = 1; Player < _num_players; Player++)
    {
        _FORTRESSES[Player].active = ST_FALSE;      // Only the person is asked.
    }
    if(Offer.bIsFortressFull)
    {
        FillFortress();
    }
    const std::vector UnitTypes(_unit_type_table, _unit_type_table + NUM_UNIT_TYPES);
    for(int Type = 0; Offer.bIsTooExpensive && (Type <= ToIndex(EUnitType::HeroChosen)); Type++)
    {
        _unit_type_table[Type].cost = 10000;
    }
    Set_Random_Seed(4711);
    Set_Stack_Garbage_Seed(FindHarmlessGarbage());
    *Offer.Trigger = ST_TRUE;

    const int UnitCount = _units;
    std::string Text = "== " + Offer.Name + "\n";
    Text += FOldGame::UseWindows([] { Determine_Offer(); }, Offer.Inputs);
    std::copy(UnitTypes.begin(), UnitTypes.end(), _unit_type_table);
    Text += "gold " + std::to_string(static_cast<int>(_players[Person].gold_reserve)) + "\n";
    Text += DescribeNewUnits(UnitCount);
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());
    Text += FOldGame::DescribeWorld();
    return Text;
}

} // namespace


TEST(FHireWindows, SamePicturesAndWorldAsBefore)
{
    SKIP_WITHOUT_OLD_GAME();
    StartWorld();
    const std::vector<FOffer> Offers =
    {
        {"mercenaries hired", &DBG_trigger_offer_merc, {Hire}},
        {"mercenaries hired, charismatic", &DBG_trigger_offer_merc, {Hire}, true},
        {"mercenaries rejected", &DBG_trigger_offer_merc, {Reject}},
        {"hero hired", &DBG_trigger_offer_hero, {Hire, Enter}},
        {"hero rejected", &DBG_trigger_offer_hero, {Reject}},
        // Somebody has to go, and is moved to a square nearby.
        {"hero hired, fortress full", &DBG_trigger_offer_hero, {Hire, Enter}, false, true},
        {"item bought", &DBG_trigger_offer_item, {Buy, FirstVaultSlot, FirstVaultSlot, Ok}},
        {"item bought, charismatic", &DBG_trigger_offer_item, {Buy, FirstVaultSlot, FirstVaultSlot, Ok}, true},
        {"item rejected", &DBG_trigger_offer_item, {RejectItem}},
        {"hero hired, charismatic", &DBG_trigger_offer_hero, {Hire, Enter}, true},
        {"hero too expensive", &DBG_trigger_offer_hero, {}, false, false, true},
    };
    FOldGame::TakeSnapshot();
    std::string Text;
    for(const FOffer & Offer : Offers)
    {
        Text += PlayOffer(Offer);
        FOldGame::RestoreSnapshot();
    }
    CheckExpectedText("HireWindows", Text);
}

// The original offered what is in memory before the first item.
TEST(FHireWindows, NoMerchantWhenThereIsNoRoomForHisItem)
{
    SKIP_WITHOUT_OLD_GAME();
    StartWorld();
    while(OldGameBridge::MakeItemForMerchant() != ST_UNDEFINED)
    {
    }
    // An item for nothing before the first one, which would be offered
    std::vector<s_ITEM> Items(NUM_ITEMS + 1);
    std::copy_n(_ITEMS, NUM_ITEMS, Items.begin() + 1);
    const s_ITEM * const Table = std::exchange(_ITEMS, &Items[1]);
    _turn = 100;
    DBG_trigger_offer_item = ST_TRUE;
    Set_Random_Seed(4711);
    Set_Stack_Garbage_Seed(FindHarmlessGarbage());

    EXPECT_EQ(FOldGame::UseWindows([] { Determine_Offer(); }, {}), "");
    _ITEMS = Table;
    EXPECT_EQ(DBG_trigger_offer_item, ST_FALSE);
    EXPECT_EQ(_players[Person].gold_reserve, 9999);
}

// The window for the name loaded its background in every frame, until the memory was used up.
TEST(FHireWindows, WindowForTheNameCanStayOpen)
{
    SKIP_WITHOUT_OLD_GAME();
    StartWorld();
    _turn = 100;
    DBG_trigger_offer_hero = ST_TRUE;
    Set_Random_Seed(4711);
    Set_Stack_Garbage_Seed(FindHarmlessGarbage());

    const int UnitCount = _units;
    constexpr int ManyFrames = 250;
    const std::string Pictures = FOldGame::UseWindows([] { Determine_Offer(); }, {Hire}, ManyFrames);
    EXPECT_FALSE(Pictures.empty());
    EXPECT_EQ(_units, UnitCount + 1);
}
