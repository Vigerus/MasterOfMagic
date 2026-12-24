// The items against the old code, with the same random numbers

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

#include <gtest/gtest.h>

#include "IItems.h"
#include "OldGameBridge.h"

#include "MOM_DAT.h"
#include "MOX_DAT.h"
#include "MOX_DEF.h"
#include "random.h"
#include "STU_GARB.h"

#include "ItemMake.h"

#include "Support/OldGame.h"

namespace
{

constexpr int ItemTypeCount = 10;

// What the old code takes for the type of the item before it is rolled
void SetGarbage(bool bGivesFourPowers)
{
    for(uint32_t Seed = 1; ; Seed++)
    {
        Set_Stack_Garbage_Seed(Seed);
        const int16_t Garbage = Stack_Garbage();
        if((bGivesFourPowers && (Garbage < it_Axe)) || (!bGivesFourPowers && (Garbage > it_Platemail)))
        {
            Set_Stack_Garbage_Seed(Seed);
            return;
        }
    }
}

bool HasFourPowers(int Type)
{
    return (Type == it_Sword) || (Type == it_Mace) || (Type == it_Staff) || (Type == it_Wand);
}

class FItemsOldGameTest : public testing::Test
{
protected:
    void Start()
    {
        FOldGame::StartNewWorld(4712);
        FOldGame::PlayTurn();
        Tables = OldGameBridge::MakeItemTables();
        Spells = OldGameBridge::MakeSpellTable();
    }

    // Without items, and with all prefabs still to come
    void Reset()
    {
        OldGameBridge::WriteItems({});
        std::fill_n(_prefab_item_table, NUM_PREFAB_ITEMS, static_cast<uint8_t>(0));
        New = CreateItems(Tables, Spells, OldGameBridge::GetWizards(), *Dice, Ids);
    }

    FItemTables Tables;
    FSpellTable Spells;
    FIdGenerator Ids;
    const std::unique_ptr<IRandom> Dice = OldGameBridge::CreateRandom();
    const std::unique_ptr<IItems> Old = OldGameBridge::CreateItems();
    std::unique_ptr<IItems> New;
};

} // namespace


// Until long after the table is full, and with some items removed again
TEST_F(FItemsOldGameTest, CreatesTheSameItems)
{
    SKIP_WITHOUT_OLD_GAME();
    Start();

    int PrefabCount = 0;
    int RandomCount = 0;
    int FullCount = 0;
    uint32_t Seed = 0;
    for(const int Books : {0, 1, 12})
    {
        for(int Player = 0; Player < _num_players; Player++)
        {
            for(TOldWizardField<int16_t> & Rank : _players[Player].spellranks)
            {
                Rank = static_cast<int16_t>(Books);
            }
        }
        for(const int Power : {0, 1, 2})
        {
            for(const int CostLimit : {0, 1, 200, 301, 700, 1000, 1200, 2501, 30000})
            {
                Reset();
                for(int Count = 0; Count < 160; Count++)
                {
                    Seed++;
                    const FWizardId Wizard = OldGameBridge::ToWizardId(Count % _num_players);

                    Set_Random_Seed(Seed * 7919);
                    const FItemId NewId = New->CreateRandom(Power, Wizard, CostLimit);
                    const uint32_t NewState = Get_Random_Seed();
                    const bool bIsThere = NewId.IsValid();
                    ASSERT_TRUE(!bIsThere || New->Find(NewId));
                    FItem NewItem = bIsThere ? *New->Find(NewId) : FItem();

                    // When there was no room, the type is not known yet, see below.
                    SetGarbage(HasFourPowers(NewItem.Type));
                    const std::vector<uint8_t> PrefabsBefore(_prefab_item_table, _prefab_item_table + NUM_PREFAB_ITEMS);
                    Set_Random_Seed(Seed * 7919);
                    FItemId OldId = Old->CreateRandom(Power, Wizard, CostLimit);
                    const bool bIsPrefab = !std::equal(PrefabsBefore.begin(), PrefabsBefore.end(), _prefab_item_table);
                    ASSERT_EQ(OldId.IsValid(), bIsThere) << Seed;
                    if(!bIsThere)
                    {
                        FullCount++;
                        // The old code leaves the item in the slot for new ones. If its type has three powers, once more with those.
                        const int OldType = _ITEMS[RANDOM_ITEM_IDX].type;
                        if(!bIsPrefab && !HasFourPowers(OldType))
                        {
                            SetGarbage(false);
                            Set_Random_Seed(Seed * 7919);
                            OldId = Old->CreateRandom(Power, Wizard, CostLimit);
                        }
                        ASSERT_EQ(Get_Random_Seed(), NewState) << Seed;
                        continue;
                    }
                    ASSERT_EQ(Get_Random_Seed(), NewState) << Seed;

                    NewItem.Id = OldId;
                    ASSERT_EQ(NewItem, *Old->Find(OldId)) << Seed << ": " << NewItem.Name << ", " << Old->Find(OldId)->Name;
                    (bIsPrefab ? PrefabCount : RandomCount)++;
                    if((Count % 9) == 8)
                    {
                        New->Remove(NewId);
                        Old->Remove(OldId);
                        EXPECT_EQ(New->Find(NewId), nullptr);
                    }
                }
            }
        }
    }
    EXPECT_GT(PrefabCount, 1000);
    EXPECT_GT(RandomCount, 3000);
    EXPECT_GT(FullCount, 500);
}


TEST_F(FItemsOldGameTest, CalculatesTheSameItems)
{
    SKIP_WITHOUT_OLD_GAME();
    Start();
    Reset();

    FRandom Mixer(99);
    int LongNameCount = 0;
    int SpellCount = 0;
    int WrappedCount = 0;
    std::array<int, NUM_ITEM_POWER_RECORDS> PowerCounts = {};
    for(int Count = 0; Count < 50000; Count++)
    {
        FItemDesign Design;
        Design.Type = Mixer.Roll(ItemTypeCount) - 1;
        Design.Icon = Mixer.Roll(116) - 1;
        const int Wanted = Mixer.Roll(NUM_ITEM_POWERS + 1) - 1;
        while(static_cast<int>(Design.Powers.size()) < Wanted)
        {
            const int Power = ((Count % 4) == 0) && Design.Powers.empty() ? FItemDesign::SpellChargesPower : Mixer.Roll(NUM_ITEM_POWER_RECORDS) - 1;
            if(std::find(Design.Powers.begin(), Design.Powers.end(), Power) == Design.Powers.end())
            {
                Design.Powers.push_back(Power);
                PowerCounts[static_cast<size_t>(Power)]++;
            }
        }
        const bool bHasSpell = std::find(Design.Powers.begin(), Design.Powers.end(), FItemDesign::SpellChargesPower) != Design.Powers.end();
        if(bHasSpell)
        {
            Design.Spell = static_cast<ESpell>(Mixer.Roll(ToIndex(ESpell::Count) - 1));
            Design.SpellCharges = Mixer.Roll(4);
            SpellCount++;
        }

        FItem Expected = Old->Calculate(Design);
        const FItem Item = New->Calculate(Design);
        if(bHasSpell && (ToIndex(Design.Spell) > 127))
        {
            // The old code takes the cost from in front of the table, because the number of the spell is a signed byte.
            Expected.Cost = Item.Cost;
        }
        // To do: goes away when FSpellInfo has a Name.
        if(bHasSpell && (*std::max_element(Design.Powers.begin(), Design.Powers.end()) == FItemDesign::SpellChargesPower))
        {
            Expected.Name = Item.Name;
        }
        ASSERT_EQ(Item, Expected) << Item.Name << " / " << Expected.Name << ", " << Item.Cost << " / " << Expected.Cost << ", spell " << ToIndex(Design.Spell);
        // 30 characters without the plus
        LongNameCount += (Expected.Name.size() == 27) ? 1 : 0;
        WrappedCount += (Item.Cost < 0) ? 1 : 0;
    }
    EXPECT_GT(LongNameCount, 0);
    EXPECT_GT(SpellCount, 5000);
    EXPECT_GT(WrappedCount, 10);
    EXPECT_GT(*std::min_element(PowerCounts.begin(), PowerCounts.end()), 100);
}
