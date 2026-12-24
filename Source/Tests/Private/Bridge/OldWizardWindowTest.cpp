#include <gtest/gtest.h>

#include "OldGameBridge.h"

#include "MOM_DAT.h"
#include "MOX_DAT.h"

#include "Support/OldGame.h"

// _players is a window onto the module Wizards.
TEST(FOldWizardWindow, PassesOnWhatTheOldCodeWrites)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(777);
    ASSERT_TRUE(OldGameBridge::AreWizardsInStep());

    IWizards & Wizards = OldGameBridge::GetWizards();
    const FWizardId Wizard = OldGameBridge::ToWizardId(2);
    _players[2].gold_reserve = 100;
    _players[2].gold_reserve += 50;
    _players[2].gold_reserve--;
    _players[2].spellranks[sbr_Chaos] = 4;
    _players[2].charismatic = 1;
    _players[2].spells_list[ToIndex(ESpell::Fireball) - 1] = static_cast<uint8_t>(ESpellState::Known);
    EXPECT_EQ(Wizards.Get(Wizard).Gold, 149);
    EXPECT_EQ(Wizards.Get(Wizard).Books[sbr_Chaos], 4);
    EXPECT_TRUE(Wizards.Get(Wizard).HasRetort(ERetort::Charismatic));
    EXPECT_EQ(Wizards.Get(Wizard).GetSpellState(ESpell::Fireball), ESpellState::Known);

    // One field after the other, also between wizards
    _players[2].mana_reserve = _players[2].gold_reserve;
    _players[3].gold_reserve = _players[2].gold_reserve;
    EXPECT_EQ(Wizards.Get(Wizard).Mana, 149);
    EXPECT_EQ(Wizards.Get(OldGameBridge::ToWizardId(3)).Gold, 149);

    // A copy is only a copy.
    s_WIZARD Copy = _players[2];
    Copy.gold_reserve = 5;
    EXPECT_EQ(Wizards.Get(Wizard).Gold, 149);

    EXPECT_TRUE(OldGameBridge::AreWizardsInStep());
}


TEST(FOldWizardWindow, ShowsWhatTheModuleChanges)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(777);

    IWizards & Wizards = OldGameBridge::GetWizards();
    const FWizardId Wizard = OldGameBridge::ToWizardId(1);
    _players[1].gold_reserve = 10;
    const int Books = _players[1].spellranks[sbr_Death];
    Wizards.AddGold(Wizard, 7);
    Wizards.AddBook(Wizard, sbr_Death);
    EXPECT_TRUE(OldGameBridge::AreWizardsInStep());
    EXPECT_EQ(_players[1].gold_reserve, 17);
    EXPECT_EQ(_players[1].spellranks[sbr_Death], Books + 1);
}
