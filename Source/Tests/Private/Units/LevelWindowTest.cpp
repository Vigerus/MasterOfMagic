// The window for a hero of a person who reaches a new level: every picture and the world afterwards, as the old code had it.

#include <cstdint>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "OldGameBridge.h"
#include "OldGameHeroes.h"
#include "OldGameUnits.h"
#include "UnitDefs.h"
#include "UnitTypes.h"

#include "MOM_DAT.h"
#include "MOX_DAT.h"
#include "MOX_DEF.h"
#include "random.h"

#include "CITYCALC.h"
#include "MainScr.h"
#include "NEXTTURN.h"
#include "Spells132.h"

#include "Support/ExpectedText.h"
#include "Support/OldGame.h"

namespace
{

constexpr int16_t Person = 0;

int16_t HireHero(EUnitType Type, int Experience, int Level)
{
    Hire_Hero(Person, static_cast<int16_t>(ToIndex(Type)), Hero_Slot_Open(Person), ST_FALSE);
    OldGameBridge::SetHeroGone(Person, ToIndex(Type));
    const int16_t Slot = static_cast<int16_t>(_units - 1);
    s_UNIT & Hero = _UNITS[Slot];
    Hero.XP = static_cast<int16_t>(Experience);
    Hero.Level = static_cast<int8_t>(Level);
    Hero.wx = _FORTRESSES[Person].wx;
    Hero.wy = _FORTRESSES[Person].wy;
    Hero.wp = _FORTRESSES[Person].wp;
    return Slot;
}

} // namespace


TEST(FLevelWindow, SamePicturesAndWorldAsBefore)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(12345);
    for(int Turn = 0; Turn < 3; Turn++)
    {
        FOldGame::PlayTurn();
    }
    HireHero(EUnitType::HeroDwarf, 19, 0);         // the next level
    HireHero(EUnitType::HeroBard, 119, 1);        // two at once: the window shows only the next
    HireHero(EUnitType::HeroHuntress, 60, 2);         // no window
    HireHero(EUnitType::HeroWarriorMage, 999, 7);       // the last level
    const int16_t Heroic = HireHero(EUnitType::HeroDraconian, 30, 0);
    _UNITS[Heroic].enchantments = UE_HEROISM;
    // Resisting uses random numbers between the windows.
    for(int Slot = 0; Slot < _units; Slot += 3)
    {
        _UNITS[Slot].mutations = static_cast<int8_t>(_UNITS[Slot].mutations | C_STASISLINGER);
    }
    ASSERT_TRUE(OldGameBridge::AreUnitsInStep());

    Set_Random_Seed(4711);
    Select_Unit_Stack(Person, &_map_x, &_map_y, _FORTRESSES[Person].wp, _FORTRESSES[Person].wx, _FORTRESSES[Person].wy);
    // Only clicks: Esc does not close this window.
    const std::vector<FInput> Clicks(20, FInput{0, 160, 100});
    std::string Text = FOldGame::UseWindows([] { Do_All_Units_XP_Check(); }, Clicks);
    Text += FOldGame::DescribeWorld();
    CheckExpectedText("LevelWindow", Text);
}
