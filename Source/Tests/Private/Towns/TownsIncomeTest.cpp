// What every wizard gets from his towns and pays in real worlds, also with what is rare in a game, as the old code gave it before it was replaced.
// The worlds come from AddWhatIsRare(): when that changes on purpose, the expected files have to be written again.

#include <array>
#include <cstddef>
#include <cstdint>
#include <sstream>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "IWizards.h"
#include "OldGameBridge.h"
#include "OldGameHeroes.h"
#include "OldGameWizards.h"

#include "MOM_DAT.h"
#include "MOX_DAT.h"
#include "MOX_DEF.h"

#include "CITYCALC.h"

#include "Support/ExpectedText.h"
#include "Support/Hash.h"
#include "Support/OldGame.h"
#include "Towns/TownsOldWorld.h"

namespace
{

constexpr size_t NumberCount = 12;
constexpr std::array<const char *, NumberCount> NumberNames = {"gold", "food", "mana", "upkeep", "enchantments", "power", "banished", "towngold", "townfood",
    "units", "nobles", "research"};
using FNumbers = std::array<int, NumberCount>;


FNumbers AskAbout(int Player)
{
    const FWizardId Wizard = OldGameBridge::ToWizardId(Player);
    const OldGameBridge::FOldIncome Income = OldGameBridge::GetIncome(Player);
    int Enchantments = 0;
    for(int Slot = 0; Slot < _cities; Slot++)
    {
        // The slot counts, too: the same sum in other towns is something else.
        Enchantments += OldGameBridge::GetTownEnchantmentUpkeep(Slot, Player) * (Slot + 1);
    }
    const FWizardPowerInput Power = OldGameBridge::ReadPowerInput().Wizards[static_cast<size_t>(Player)];
    const FGoldIncomeInput Gold = OldGameBridge::ReadGoldIncomeInput(Wizard);
    const FMagicIncomeInput Magic = OldGameBridge::ReadMagicIncomeInput(Wizard);
    return {Income.Gold, Income.Food, Income.Mana, OldGameBridge::GetManaUpkeep(Player), Enchantments, Power.TownPower, Power.bIsBanished ? 1 : 0,
        Gold.TownGold, Gold.TownFood, Gold.NormalUnits, Gold.NobleHeroes, Magic.ExtraResearch};
}


class FTownsIncomeTest : public TownFakes::FOldWorldTest
{
protected:
    void HireNobles()
    {
        for(int Player = 0; Player < _num_players; Player++)
        {
            for(int Type = 0; Type < NUM_HERO_TYPES; Type++)
            {
                const bool bIsNoble = (_HEROES2[Player]->heroes[Type].abilities & HSA_NOBLE) != 0;
                if(bIsNoble && Maybe(40) && (OldGameBridge::FindFreeHeroSlot(Player) != ST_UNDEFINED))
                {
                    OldGameBridge::HireHero(Player, Type);
                }
            }
        }
    }

    // What AddWhatIsRare() leaves out
    void ChangeWhatCounts()
    {
        for(int Player = 0; Player < _num_players; Player++)
        {
            _players[Player].channeler = static_cast<int16_t>(Maybe(40) ? 1 : 0);
        }
        g_timestop_player_num = static_cast<int16_t>(Maybe(30) ? (1 + Pick(_num_players)) : 0);
    }

    void AskAboutAll(std::vector<int> & Numbers)
    {
        for(int Player = 0; Player < _num_players; Player++)
        {
            const FNumbers Answers = AskAbout(Player);
            Numbers.insert(Numbers.end(), Answers.begin(), Answers.end());
            const bool bStopsTime = (g_timestop_player_num == Player + 1);
            StoppedCount += bStopsTime ? 1 : 0;
            ChannelerCount += (_players[Player].channeler > 0) ? 1 : 0;
            NobleCount += (Answers[10] > 0) ? 1 : 0;
            HungryCount += (!bStopsTime && (Answers[1] < 0)) ? 1 : 0;
        }
    }

    int StoppedCount = 0;
    int ChannelerCount = 0;
    int NobleCount = 0;
    int HungryCount = 0;
};

} // namespace


TEST_P(FTownsIncomeTest, IsAsTheOldCodeGaveIt)
{
    SKIP_WITHOUT_OLD_GAME();
    constexpr int TurnCount = 60;
    constexpr int TurnsPerQuestion = 4;
    constexpr int RareWorldCount = 6;

    FOldGame::StartNewWorld(static_cast<uint32_t>(GetParam()));
    std::ostringstream Text;
    for(int Turn = 1; Turn <= TurnCount; Turn++)
    {
        SCOPED_TRACE("turn " + std::to_string(Turn));
        if((Turn % TurnsPerQuestion) == 0)
        {
            std::vector<int> Numbers;
            AskAboutAll(Numbers);
            for(size_t Index = 0; Index < Numbers.size(); Index++)
            {
                if((Index % NumberCount) == 0)
                {
                    Text << "turn " << Turn << " wizard " << (Index / NumberCount);
                }
                Text << " " << NumberNames[Index % NumberCount] << " " << Numbers[Index] << (((Index % NumberCount) == NumberCount - 1) ? "\n" : "");
            }

            FOldGame::TakeSnapshot();
            const int16_t TimeStop = g_timestop_player_num;
            HireNobles();
            for(int World = 0; World < RareWorldCount; World++)
            {
                AddWhatIsRare();
                ChangeWhatCounts();
                Numbers.clear();
                AskAboutAll(Numbers);
                Text << "turn " << Turn << " rare " << World << " " << ToHex(HashBytes(Numbers.data(), Numbers.size() * sizeof(int))) << "\n";
            }
            FOldGame::RestoreSnapshot();
            g_timestop_player_num = TimeStop;
            grand_vizier = ST_FALSE;
            Reset_City_Area_Bitfields();
        }
        FOldGame::PlayTurn();
    }
    CheckExpectedText("TownsIncome" + std::to_string(GetParam()), Text.str());

    EXPECT_GT(StoppedCount, 10);
    EXPECT_GT(ChannelerCount, 100);
    EXPECT_GT(NobleCount, 100);
    EXPECT_GT(HungryCount, 10);
}

INSTANTIATE_TEST_SUITE_P(Seeds, FTownsIncomeTest, testing::Values(12345, 777, 42));
