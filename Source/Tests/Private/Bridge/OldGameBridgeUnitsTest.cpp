#include <algorithm>
#include <cstring>
#include <memory>
#include <vector>

#include <gtest/gtest.h>

#include "OldGameBridge.h"
#include "OldGameHeroes.h"
#include "OldGameItems.h"

#include "MOM_DAT.h"
#include "MOX_DAT.h"
#include "MOX_DEF.h"

#include "CITYCALC.h"
#include "OldGameUnits.h"
#include "INITGAME.h"
#include "ItemMake.h"
#include "NEXTTURN.h"
#include "Spells130.h"

#include "Support/EmptyModules.h"
#include "Support/OldGame.h"

namespace
{

// After some turns, with heroes and items
void Start()
{
    FOldGame::StartNewWorld(778);
    for(int Turn = 0; Turn < 40; Turn++)
    {
        FOldGame::PlayTurn();
    }
    for(int16_t Player = 0; Player < _num_players; Player++)
    {
        const int16_t Slot = OldGameBridge::FindFreeHeroSlot(Player);
        const int16_t Type = OldGameBridge::PickRandomHero(Player, true, 0);
        ASSERT_NE(Slot, ST_UNDEFINED);
        ASSERT_NE(Type, ST_UNDEFINED);
        OldGameBridge::HireHero(Player, Type);
        OldGameBridge::SetHeroGone(Player, Type);
        _players[Player].Heroes[Slot].Items[2] = OldGameBridge::MakeItem(0, Player, 0);
        OldGameBridge::SetVaultItem(Player, 1, OldGameBridge::MakeItem(2, Player, 0));
    }
    OldGameBridge::KillUnit(3, EUnitLoss::Killed);
    Delete_Dead_Units();
}

template<typename T>
std::vector<char> CopyBytes(const T * Data, size_t Count)
{
    const char * Bytes = reinterpret_cast<const char *>(Data);
    return std::vector<char>(Bytes, Bytes + (Count * sizeof(T)));
}

} // namespace


TEST(FOldGameBridgeUnits, KeepsTheUnits)
{
    SKIP_WITHOUT_OLD_GAME();
    Start();

    const int16_t Count = _units;
    const std::vector<char> UnitsBefore = CopyBytes(_UNITS, static_cast<size_t>(Count));
    const std::vector<char> WizardsBefore = CopyBytes(_players, static_cast<size_t>(_num_players));

    const std::vector<FUnit> Units = OldGameBridge::ReadUnits();
    ASSERT_EQ(Units.size(), static_cast<size_t>(Count));
    EXPECT_GE(std::count_if(Units.begin(), Units.end(), [](const FUnit & Unit) { return Unit.Hero.has_value(); }), _num_players);

    OldGameBridge::WriteUnits(Units);
    EXPECT_EQ(_units, Count);
    EXPECT_EQ(CopyBytes(_UNITS, static_cast<size_t>(Count)), UnitsBefore);
    EXPECT_EQ(CopyBytes(_players, static_cast<size_t>(_num_players)), WizardsBefore);
    EXPECT_EQ(OldGameBridge::ReadUnits(), Units);
}


TEST(FOldGameBridgeUnits, KeepsHeroesAndItems)
{
    SKIP_WITHOUT_OLD_GAME();
    Start();
    _HEROES2_writable[0]->heroes[5].Level = -3;      // dead, level 2

    for(int Player = 0; Player < _num_players; Player++)
    {
        const std::vector<char> Before = CopyBytes(_HEROES2[Player], 1);
        for(int Type = 0; Type < NUM_HERO_TYPES; Type++)
        {
            const FWizardId Wizard = OldGameBridge::ToWizardId(Player);
            const FHero Hero = OldGameBridge::ReadHero(Wizard, static_cast<EUnitType>(Type));
            OldGameBridge::WriteHero(Wizard, static_cast<EUnitType>(Type), Hero);
            EXPECT_EQ(OldGameBridge::ReadHero(Wizard, static_cast<EUnitType>(Type)), Hero);
        }
        EXPECT_EQ(CopyBytes(_HEROES2[Player], 1), Before);
    }
    EXPECT_EQ(OldGameBridge::ReadHero(OldGameBridge::ToWizardId(0), static_cast<EUnitType>(5)).State, EHeroState::Dead);
    EXPECT_EQ(OldGameBridge::ReadHero(OldGameBridge::ToWizardId(0), static_cast<EUnitType>(5)).Level, 2);

    const std::vector<char> ItemsBefore = CopyBytes(_ITEMS, LAST_ACTIVE_ITEM_IDX);
    const std::vector<FItem> Items = OldGameBridge::ReadItems();
    EXPECT_GE(Items.size(), static_cast<size_t>(2 * _num_players));
    OldGameBridge::WriteItems(Items);
    EXPECT_EQ(CopyBytes(_ITEMS, LAST_ACTIVE_ITEM_IDX), ItemsBefore);
}


TEST(FOldGameBridgeUnits, LoadsTheTables)
{
    SKIP_WITHOUT_OLD_GAME();
    Start();

    const FHeroTypeTable HeroTypes = OldGameBridge::MakeHeroTypeTable();
    ASSERT_EQ(HeroTypes.size(), static_cast<size_t>(NUM_HERO_TYPES));
    for(const FHeroTypeInfo & Hero : HeroTypes)
    {
        ASSERT_EQ(Hero.Names.size(), 5u);
        EXPECT_TRUE(std::none_of(Hero.Names.begin(), Hero.Names.end(), [](const std::string & Name) { return Name.empty(); }));
    }

    // The old code gives a hero the name from the same place.
    for(const FUnit & Unit : OldGameBridge::ReadUnits())
    {
        if(Unit.Hero)
        {
            EXPECT_EQ(Unit.Hero->Name, HeroTypes[static_cast<size_t>(ToIndex(Unit.Type))].Names[Unit.Owner.GetValue() - 1]);
        }
    }

    // Every prefab survives the way through the old table.
    const FItemTables Tables = OldGameBridge::MakeItemTables();
    ASSERT_EQ(Tables.Powers.size(), static_cast<size_t>(NUM_ITEM_POWER_RECORDS));
    ASSERT_EQ(Tables.Prefabs.size(), static_cast<size_t>(NUM_PREFAB_ITEMS));
    for(const FPrefabItem & Prefab : Tables.Prefabs)
    {
        EXPECT_GT(Prefab.Item.Cost, 0) << Prefab.Item.Name;
        FItem Item = Prefab.Item;
        Item.Id = FItemId(1);
        OldGameBridge::WriteItems({Item});
        EXPECT_EQ(OldGameBridge::ReadItems(), std::vector<FItem>{Item});
    }
}


// Items made of chosen powers, which the old code only does in its window
TEST(FOldGameBridgeUnits, CalculatesItems)
{
    SKIP_WITHOUT_OLD_GAME();
    Start();

    const std::unique_ptr<IItems> Items = OldGameBridge::CreateItems();
    FItemDesign Design;
    Design.Type = it_Sword;
    Design.Icon = 3;
    Design.Powers = {2, FItemDesign::SpellChargesPower};
    Design.Spell = ESpell::Fireball;
    Design.SpellCharges = 2;
    const FItem Item = Items->Calculate(Design);
    EXPECT_EQ(Item.Attack, 3);
    EXPECT_EQ(Item.Icon, 3);
    EXPECT_EQ(Item.Spell, ESpell::Fireball);
    EXPECT_EQ(Item.SpellCharges, 2);
    EXPECT_EQ(Item.Name, "+3 Sword of Fireball x2");

    const FItemId Id = Items->Add(Item);
    ASSERT_TRUE(Id.IsValid());
    ASSERT_NE(Items->Find(Id), nullptr);
    EXPECT_EQ(Items->Find(Id)->Cost, Item.Cost);
    Items->Remove(Id);
    EXPECT_EQ(Items->Find(Id), nullptr);
}
