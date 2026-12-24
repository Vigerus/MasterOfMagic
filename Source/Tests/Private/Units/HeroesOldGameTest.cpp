// The heroes against the old code, with the same random numbers

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <memory>
#include <optional>
#include <vector>

#include <gtest/gtest.h>

#include "IHeroes.h"
#include "OldGameBridge.h"

#include "MOM_DAT.h"
#include "MOX_DAT.h"
#include "MOX_DEF.h"
#include "random.h"

#include "CITYCALC.h"
#include "INITGAME.h"
#include "NEXTTURN.h"
#include "Spells130.h"

#include "Support/OldGame.h"

namespace
{

constexpr uint32_t SeedCount = 100;
constexpr int16_t GoneLevel = -20;

class FHeroesOldGameTest : public testing::Test
{
protected:
    void Start()
    {
        FOldGame::StartNewWorld(4711);
        FOldGame::PlayTurn();
        UnitTypes = OldGameBridge::MakeUnitTypeTable();
        HeroTypes = OldGameBridge::MakeHeroTypeTable();
        Heroes = CreateHeroes(UnitTypes, HeroTypes, OldGameBridge::GetWizards(), *Dice);
    }

    void ReadAllHeroes()
    {
        for(const FWizardId Wizard : OldGameBridge::GetWizards().GetAll())
        {
            for(int Type = 0; Type < NUM_HERO_TYPES; Type++)
            {
                Heroes->Set(Wizard, static_cast<EUnitType>(Type), OldGameBridge::ReadHero(Wizard, static_cast<EUnitType>(Type)));
            }
        }
    }

    // Some of the heroes are dead or gone, some wizards have no books, and some are famous.
    static void MixUp(uint32_t Seed)
    {
        FRandom Mixer(Seed * 7919);
        for(int Player = 0; Player < _num_players; Player++)
        {
            for(s_HERO & Hero : _HEROES2[Player]->heroes)
            {
                const int Kind = Mixer.Roll(4);
                Hero.Level = static_cast<int16_t>((Kind == 1) ? GoneLevel : ((Kind == 2) ? -Mixer.Roll(8) : (Mixer.Roll(9) - 1)));
                if((Seed % 5) == 0)
                {
                    Hero.Level = GoneLevel;
                }
            }
            _players[Player].fame = static_cast<uint16_t>(Mixer.Roll(60) - 1);
            _players[Player].spellranks[sbr_Life] = static_cast<int16_t>(Mixer.Roll(2) - 1);
            _players[Player].spellranks[sbr_Death] = static_cast<int16_t>(Mixer.Roll(2) - 1);
        }
    }

    FUnitTypeTable UnitTypes;
    FHeroTypeTable HeroTypes;
    const std::unique_ptr<IRandom> Dice = OldGameBridge::CreateRandom();
    std::unique_ptr<IHeroes> Heroes;
};

} // namespace


TEST_F(FHeroesOldGameTest, RollsTheSameHeroes)
{
    SKIP_WITHOUT_OLD_GAME();
    Start();
    for(uint32_t Seed = 1; Seed <= SeedCount; Seed++)
    {
        Set_Random_Seed(Seed * 104729);
        Init_Heroes();
        const uint32_t OldState = Get_Random_Seed();

        Set_Random_Seed(Seed * 104729);
        Heroes->Roll();
        ASSERT_EQ(Get_Random_Seed(), OldState) << Seed;
        for(const FWizardId Wizard : OldGameBridge::GetWizards().GetAll())
        {
            for(int Index = 0; Index < NUM_HERO_TYPES; Index++)
            {
                const EUnitType Type = static_cast<EUnitType>(Index);
                FHero Expected = OldGameBridge::ReadHero(Wizard, Type);
                Expected.Name = HeroTypes[static_cast<size_t>(Index)].Names[Wizard.GetValue() - 1];
                ASSERT_EQ(Heroes->Get(Wizard, Type), Expected) << Seed << ", hero " << Index;
            }
        }
    }
}


TEST_F(FHeroesOldGameTest, PicksTheSameHeroes)
{
    SKIP_WITHOUT_OLD_GAME();
    Start();
    int FoundCount = 0;
    int NoneCount = 0;
    int NoChampionCount = 0;
    for(uint32_t Seed = 1; Seed <= SeedCount; Seed++)
    {
        MixUp(Seed);
        ReadAllHeroes();
        for(const FWizardId Wizard : OldGameBridge::GetWizards().GetAll())
        {
            const int16_t Player = static_cast<int16_t>(OldGameBridge::ToPlayerIndex(Wizard));
            for(const IHeroes::EClass Class : {IHeroes::EClass::Any, IHeroes::EClass::Hero, IHeroes::EClass::Champion})
            {
                for(const bool bIsFree : {false, true})
                {
                    Set_Random_Seed(Seed * 104729);
                    const int16_t Old = Pick_Random_Hero(Player, bIsFree ? ST_TRUE : ST_FALSE, static_cast<int16_t>(Class));
                    const uint32_t OldState = Get_Random_Seed();

                    Set_Random_Seed(Seed * 104729);
                    const std::optional<EUnitType> New = Heroes->PickRandom(Wizard, Class, bIsFree, Player_Fame(Player));
                    ASSERT_EQ(New ? ToIndex(*New) : ST_UNDEFINED, Old) << Seed;
                    ASSERT_EQ(Get_Random_Seed(), OldState) << Seed;

                    (New ? FoundCount : NoneCount)++;
                    NoChampionCount += ((Class == IHeroes::EClass::Champion) && New && (*New < EUnitType::HeroUnknown)) ? 1 : 0;
                }
            }
        }
    }
    EXPECT_GT(FoundCount, 1000);
    EXPECT_GT(NoneCount, 300);
    EXPECT_GT(NoChampionCount, 5);
}


TEST_F(FHeroesOldGameTest, FindsTheSameDead)
{
    SKIP_WITHOUT_OLD_GAME();
    Start();
    for(uint32_t Seed = 1; Seed <= SeedCount; Seed++)
    {
        MixUp(Seed);
        ReadAllHeroes();
        for(const FWizardId Wizard : OldGameBridge::GetWizards().GetAll())
        {
            // The list of Cast_Resurrection()
            const int16_t Player = static_cast<int16_t>(OldGameBridge::ToPlayerIndex(Wizard));
            std::vector<EUnitType> Expected;
            for(int Type = 0; Type < NUM_HERO_TYPES - 1; Type++)
            {
                const int16_t Level = _HEROES2[Player]->heroes[Type].Level;
                if((Level < 0) && (Level != GoneLevel))
                {
                    Expected.push_back(static_cast<EUnitType>(Type));
                }
            }
            ASSERT_EQ(Heroes->GetDead(Wizard), Expected);
            ASSERT_EQ(static_cast<int>(Expected.size()), Player_Dead_Hero_Count(Player));
        }
    }
}


TEST_F(FHeroesOldGameTest, HaveTheSameSlots)
{
    SKIP_WITHOUT_OLD_GAME();
    Start();
    for(int16_t Type = 0; Type < NUM_HERO_TYPES; Type++)
    {
        int16_t OldSlots[NUM_HERO_ITEM_SLOTS] = {};
        Hero_Slot_Types(Type, OldSlots);
        const std::array<int, NUM_HERO_ITEM_SLOTS> Slots = GetItemSlots(UnitTypes[static_cast<size_t>(Type)].HeroType);
        EXPECT_TRUE(std::equal(Slots.begin(), Slots.end(), std::begin(OldSlots))) << Type;
    }
}
