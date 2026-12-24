#include <cstdint>
#include <cstring>

#include <gtest/gtest.h>

#include "OldGameBridge.h"
#include "OldGameHeroes.h"
#include "OldGameItems.h"

#include "MOM_DAT.h"
#include "MOX_DAT.h"
#include "MOX_DEF.h"

#include "CITYCALC.h"
#include "ItemScrn.h"
#include "MainScr.h"

#include "Support/OldGame.h"

extern int16_t m_cursor_item_idx;
extern int16_t m_item_slot_idx;

namespace
{

constexpr int16_t Person = 0;

int16_t GetVaultItem(int VaultSlot)
{
    return _players[Person].Vault_Items[VaultSlot];
}

} // namespace


// The screen for items: pick up, put down, and swap with what is there. The mouse holds an item that is in no slot.
TEST(FOldGameItems, MoveBetweenMouseVaultAndHero)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(4711);
    ASSERT_TRUE(OldGameBridge::AreItemsInStep());

    const int16_t First = OldGameBridge::MakeItem(0, Person, 0);
    const int16_t Second = OldGameBridge::MakeItem(0, Person, 0);
    ASSERT_NE(First, Second);
    m_cursor_item_idx = First;
    m_item_slot_idx = VAULT_HERO_SLOT_IDX;
    Move_Item(VAULT_HERO_SLOT_IDX, 2);
    EXPECT_EQ(GetVaultItem(2), First);
    EXPECT_EQ(m_cursor_item_idx, ST_UNDEFINED);
    EXPECT_TRUE(OldGameBridge::AreItemsInStep());

    m_cursor_item_idx = Second;
    Move_Item(VAULT_HERO_SLOT_IDX, 2);
    EXPECT_EQ(GetVaultItem(2), Second);
    EXPECT_EQ(m_cursor_item_idx, First);
    EXPECT_TRUE(OldGameBridge::AreItemsInStep());

    m_cursor_item_idx = ST_UNDEFINED;
    Move_Item(VAULT_HERO_SLOT_IDX, 2);
    EXPECT_EQ(GetVaultItem(2), ST_UNDEFINED);
    EXPECT_EQ(m_cursor_item_idx, Second);
    EXPECT_TRUE(OldGameBridge::AreItemsInStep());

    // The same with a hero. Items of the same kind always fit.
    const int16_t Slot = OldGameBridge::FindFreeHeroSlot(Person);
    OldGameBridge::HireHero(Person, 7);
    _ITEMS_writable[First] = _ITEMS[Second];
    OldGameBridge::TakeOverGame();
    _players[Person].Heroes[Slot].Items[1] = First;
    m_item_slot_idx = Slot;
    Move_Item(Slot, 1);
    EXPECT_EQ(_players[Person].Heroes[Slot].Items[1], Second);
    EXPECT_EQ(m_cursor_item_idx, First);
}


TEST(FOldGameItems, AreAddedAndRemoved)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(4711);

    // One that is being made becomes an item with all its bytes, and the draft stays.
    const int16_t Pattern = OldGameBridge::MakeItem(2, Person, 0);
    _ITEMS_writable[MAX_ITEM_COUNT] = _ITEMS[Pattern];
    const int16_t Added = OldGameBridge::AddItem(MAX_ITEM_COUNT);
    ASSERT_NE(Added, ST_UNDEFINED);
    EXPECT_EQ(std::memcmp(&_ITEMS[Added], &_ITEMS[MAX_ITEM_COUNT], sizeof(s_ITEM)), 0);
    EXPECT_TRUE(OldGameBridge::AreItemsInStep());

    OldGameBridge::SetVaultItem(Person, 0, Pattern);
    OldGameBridge::RemoveItem(Added);
    OldGameBridge::RemoveItem(Added);               // nothing is there any more
    EXPECT_LE(_ITEMS[Added].cost, 0);
    EXPECT_TRUE(OldGameBridge::AreItemsInStep());

    // The slot is used again, but it is another item.
    const FWizardId Wizard = OldGameBridge::ToWizardId(Person);
    const FItemId Kept = OldGameBridge::CreateItems()->GetVault(Wizard)[0];
    EXPECT_TRUE(Kept.IsValid());
    EXPECT_EQ(OldGameBridge::MakeItem(0, Person, 0), Added);
    EXPECT_EQ(OldGameBridge::CreateItems()->GetVault(Wizard)[0], Kept);
    EXPECT_TRUE(OldGameBridge::AreItemsInStep());

    _ITEMS_writable[Added].attack = 100;
    EXPECT_FALSE(OldGameBridge::AreItemsInStep());
}
