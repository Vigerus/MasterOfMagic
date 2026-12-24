// What a person sees when a spell brings a hero: every picture, and the hero and the world afterwards, as the old code had it.

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "OldGameBridge.h"
#include "OldGameHeroes.h"
#include "OldGameUnits.h"

#include "MOM_DAT.h"
#include "MOX_DAT.h"
#include "MOX_DEF.h"
#include "STU_GARB.h"
#include "random.h"

#include "MainScr_Maps.h"
#include "Spells132.h"

#include "HireWindows.h"
#include "Support/ExpectedText.h"
#include "Support/OldGame.h"

using namespace HireWindows;

namespace
{

constexpr FInput Escape{27};
constexpr FInput AfterAnimation = Escape;       // the animation of a summoning swallows it
constexpr FInput SecondHero{0, 160, 108};

struct FSpell
{
    std::string Name;
    std::function<void()> Cast;
    std::vector<FInput> Inputs;
    std::function<void()> Prepare;
};

// Not at the fortress, so that both places can be told apart.
void MoveSummoningCircle()
{
    _players[Person].summon_wx = static_cast<int8_t>(_FORTRESSES[Person].wx + 1);
    _players[Person].summon_wy = _FORTRESSES[Person].wy;
    _players[Person].summon_wp = _FORTRESSES[Person].wp;
}

// The main screen still has the units of the case before.
void ForgetDrawnUnits()
{
    _unit_stack_count = 0;
    Set_Unit_Draw_Priority();
    Set_Entities_On_Map_Window(_map_x, _map_y, _map_plane);
}

std::string PlaySpell(const FSpell & Spell)
{
    if(Spell.Prepare)
    {
        Spell.Prepare();
    }
    MoveSummoningCircle();
    ForgetDrawnUnits();
    Set_Random_Seed(4711);
    Set_Stack_Garbage_Seed(4711);

    const int UnitCount = _units;
    std::string Text = "== " + Spell.Name + "\n";
    Text += FOldGame::UseWindows(Spell.Cast, Spell.Inputs);
    Text += DescribeNewUnits(UnitCount);
    Text += "view " + std::to_string(_active_world_x) + " " + std::to_string(_active_world_y)
        + " garbage " + std::to_string(Get_Stack_Garbage_Seed()) + "\n";
    EXPECT_TRUE(OldGameBridge::AreUnitsInStep());
    EXPECT_TRUE(OldGameBridge::AreHeroesInStep());
    Text += FOldGame::DescribeWorld();
    return Text;
}

std::string PlaySpells(const std::vector<FSpell> & Spells)
{
    StartWorld();
    FOldGame::TakeSnapshot();
    std::string Text;
    for(const FSpell & Spell : Spells)
    {
        Text += PlaySpell(Spell);
        FOldGame::RestoreSnapshot();
    }
    return Text;
}

// Nobody is ever dead in the real game, so he is made dead here, with a negative level.
void Kill(int Type, int Experience, const char * Name)
{
    OldGameBridge::SetHeroLost(Person, Type, -3, Experience, Name);
}

} // namespace


TEST(FSummonHeroes, SamePicturesAndWorldAsBefore)
{
    SKIP_WITHOUT_OLD_GAME();
    CheckExpectedText("SummonHeroes", PlaySpells(
    {
        {"hero accepted", [] { Cast_Summon_Hero(Person, 1); }, {AfterAnimation, Hire, Enter}, {}},
        {"hero rejected", [] { Cast_Summon_Hero(Person, 1); }, {AfterAnimation, Reject}, {}},
        {"champion accepted", [] { Cast_Summon_Hero(Person, 2); }, {AfterAnimation, Hire, Enter}, {}},
        {"the chosen", [] { Cast_Incarnation(Person); }, {Hire, Enter}, {}},
    }));
}


TEST(FResurrection, SamePicturesAndWorldAsBefore)
{
    SKIP_WITHOUT_OLD_GAME();
    CheckExpectedText("Resurrection", PlaySpells(
    {
        {"nobody to bring back", [] { Cast_Resurrection(Person); }, {}, {}},
        {"one brought back", [] { Cast_Resurrection(Person); }, {}, [] { Kill(4, 130, "Torin"); }},
        {"the second of two brought back", [] { Cast_Resurrection(Person); }, {SecondHero, Escape},
            [] { Kill(4, 130, "Torin"); Kill(9, 70, "Mira"); }},
    }));
}
