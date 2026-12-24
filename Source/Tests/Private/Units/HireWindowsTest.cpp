// What a person sees when mercenaries or a hero offer themselves: every picture, and gold, new units and the world afterwards, as the old code had it.

#include <cstdint>
#include <sstream>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "OldGameBridge.h"
#include "OldGameUnits.h"

#include "MOM_DAT.h"
#include "MOX_DAT.h"
#include "MOX_DEF.h"
#include "STU_DBG.h"
#include "STU_GARB.h"
#include "random.h"

#include "NEXTTURN.h"

#include "Support/ExpectedText.h"
#include "Support/OldGame.h"

namespace
{

constexpr int16_t Person = 0;
constexpr FInput Hire{0, 270, 168};
constexpr FInput Reject{0, 270, 187};
constexpr FInput Enter{13};       // the window for the name only shows its picture again, and Esc after it closes the window

struct FOffer
{
    std::string Name;
    int16_t * Trigger = nullptr;
    std::vector<FInput> Inputs;
    bool bIsCharismatic = false;
    bool bIsFortressFull = false;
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

std::string DescribeNewUnits(int FirstSlot)
{
    std::ostringstream Text;
    for(int Slot = FirstSlot; Slot < _units; Slot++)
    {
        const s_UNIT & Unit = _UNITS[Slot];
        Text << "unit type " << static_cast<int>(Unit.type) << " level " << static_cast<int>(Unit.Level) << " experience " << static_cast<int>(Unit.XP)
            << " moves " << static_cast<int>(Unit.moves2) << " finished " << static_cast<int>(Unit.Finished)
            << " hero slot " << static_cast<int>(Unit.Hero_Slot) << "\n";
    }
    for(const s_OWNED_HERO & Hero : _players[Person].Heroes)
    {
        if(Hero.unit_idx != ST_UNDEFINED)
        {
            Text << "hero " << static_cast<const char *>(Hero.name) << "\n";
        }
    }
    return Text.str();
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
    Set_Random_Seed(4711);
    Set_Stack_Garbage_Seed(FindHarmlessGarbage());
    *Offer.Trigger = ST_TRUE;

    const int UnitCount = _units;
    std::string Text = "== " + Offer.Name + "\n";
    Text += FOldGame::UseWindows([] { Determine_Offer(); }, Offer.Inputs);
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
    FOldGame::StartNewWorld(12345);
    for(int Turn = 0; Turn < 3; Turn++)
    {
        FOldGame::PlayTurn();
    }
    const std::vector<FOffer> Offers =
    {
        {"mercenaries hired", &DBG_trigger_offer_merc, {Hire}},
        {"mercenaries hired, charismatic", &DBG_trigger_offer_merc, {Hire}, true},
        {"mercenaries rejected", &DBG_trigger_offer_merc, {Reject}},
        {"hero hired", &DBG_trigger_offer_hero, {Hire, Enter}},
        {"hero rejected", &DBG_trigger_offer_hero, {Reject}},
        // Somebody has to go, and is moved to a square nearby.
        {"hero hired, fortress full", &DBG_trigger_offer_hero, {Hire, Enter}, false, true},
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
