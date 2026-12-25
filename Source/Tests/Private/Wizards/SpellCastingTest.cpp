// What the casting of an overland spell takes at the turn change.

#include <gtest/gtest.h>

#include "MOM_DAT.h"
#include "MOX_DAT.h"
#include "SpellDefs.h"

#include "NEXTTURN.h"

#include "Support/OldGame.h"


// What was left of its cost went below 0, which was a very high cost.
TEST(FSpellCasting, CheapSpellOfReturnOfAComputerPlayerEnds)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(12345);

    constexpr int Player = 1;
    s_WIZARD & Wizard = _players[Player];
    All_Players_Apply_Spell_Casting();
    ASSERT_GT(Wizard.Nominal_Skill, 1);
    Wizard.casting_spell_idx = ToIndex(ESpell::SpellOfReturn);
    Wizard.casting_cost_remaining = 1;
    All_Players_Apply_Spell_Casting();
    EXPECT_EQ(Wizard.casting_cost_remaining, 0);
}
