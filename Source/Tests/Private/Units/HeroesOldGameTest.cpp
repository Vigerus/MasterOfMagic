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

#include "HeroCreation.h"
#include "HeroUtils.h"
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

class FHeroesOldGameTest : public testing::Test
{
protected:
    void Start()
    {
        FOldGame::StartNewWorld(4711);
        FOldGame::PlayTurn();
        UnitTypes = OldGameBridge::MakeUnitTypeTable();
        HeroTypes = OldGameBridge::MakeHeroTypeTable();
    }

    FUnitTypeTable UnitTypes;
    FHeroTypeTable HeroTypes;
    const std::unique_ptr<IRandom> Dice = OldGameBridge::CreateRandom();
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
        const std::vector<FWizardId> Wizards = OldGameBridge::GetWizards().GetAll();
        const std::vector<FHeroRoster> Rosters = RollHeroes(Wizards.size(), UnitTypes, HeroTypes, *Dice);
        ASSERT_EQ(Get_Random_Seed(), OldState) << Seed;
        for(size_t Index = 0; Index < Wizards.size(); Index++)
        {
            const FHeroRoster Old = OldGameBridge::ReadHeroes(Wizards[Index]);
            ASSERT_EQ(Rosters[Index].GetCandidates().size(), static_cast<size_t>(NUM_HERO_TYPES));
            ASSERT_EQ(Old.GetCandidates().size(), static_cast<size_t>(NUM_HERO_TYPES));
            for(size_t Type = 0; Type < NUM_HERO_TYPES; Type++)
            {
                FHero Expected = Old.GetCandidates()[Type];
                Expected.Name = HeroTypes[Type].Names[Wizards[Index].GetValue() - 1];
                Expected.Experience = 0;
                ASSERT_EQ(Rosters[Index].GetCandidates()[Type], Expected) << Seed << ", hero " << Type;
            }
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
        const std::array<int, NUM_HERO_ITEM_SLOTS> Slots = HeroUtils::GetItemSlots(UnitTypes[static_cast<size_t>(Type)].HeroType);
        EXPECT_TRUE(std::equal(Slots.begin(), Slots.end(), std::begin(OldSlots))) << Type;
    }
}
