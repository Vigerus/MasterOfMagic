#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>

#include <gtest/gtest.h>

#include "OldGameBridge.h"

#include "MOM_DAT.h"
#include "MOX_DAT.h"

#include "Combat.h"

#include "Support/OldBattle.h"
#include "Support/OldGame.h"

namespace
{

constexpr int Attacker = 0;
constexpr int Defender = 1;

} // namespace


// Every rule may change every field, so each byte must survive reading and writing. Only for drawing, or never used: not in FBattleUnit.
TEST(FOldGameBridgeBattle, KeepsABattle)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(4711);
    FOldBattle Battle(Attacker, Defender, cs_City);
    Battle.Add(EUnitType::MagicSpirit, Attacker, {10, 10});
    Battle.Add(EUnitType::HighManMagicians, Defender, {6, 12});
    Battle.Add(EUnitType::Hydra, Attacker, {11, 10});
    battlefield->walled = ST_TRUE;
    battlefield->walls[1][3] = 1;
    battlefield->walls[2][3] = 2;
    for(int Index = 0; Index < NUM_COMBAT_ENCHANTMENTS * 2; Index++)
    {
        combat_enchantments[Index] = static_cast<int8_t>(Index % 4);
    }
    // Any numbers, but a valid player, unit and state
    for(int Index = 0; Index < _combat_total_unit_count; Index++)
    {
        s_BATTLE_UNIT & Unit = battle_units[Index];
        const s_BATTLE_UNIT Before = Unit;
        for(size_t Byte = 0; Byte < sizeof(Unit); Byte++)
        {
            reinterpret_cast<uint8_t *>(&Unit)[Byte] = static_cast<uint8_t>((Byte * 37) + (static_cast<size_t>(Index) * 11) + 5);
        }
        Unit.unit_idx = Before.unit_idx;
        Unit.controller_idx = Before.controller_idx;
        Unit.status = static_cast<int8_t>(Index + 3);
        Unit.race = Before.race;
    }

    std::array<s_BATTLE_UNIT, 3> UnitsBefore;
    std::copy(battle_units, battle_units + UnitsBefore.size(), UnitsBefore.begin());
    const s_BATTLEFIELD FieldBefore = *battlefield;
    std::array<int8_t, NUM_COMBAT_ENCHANTMENTS * 2> EnchantmentsBefore;
    std::copy(combat_enchantments, combat_enchantments + EnchantmentsBefore.size(), EnchantmentsBefore.begin());

    const FBattleState State = OldGameBridge::ReadBattle();
    ASSERT_EQ(State.Units.size(), UnitsBefore.size());
    EXPECT_EQ(State.Field.Walls[1][3], EWallState::Intact);
    EXPECT_EQ(State.Field.Walls[2][3], EWallState::Broken);
    EXPECT_EQ(State.GetSide(EBattleSide::Defender).Get(EBattleEnchantment::Darkness), DARKNESS_DFNDR % 4);

    // The fields that are read are cleared first, so one that is not written is found.
    for(size_t Index = 0; Index < UnitsBefore.size(); Index++)
    {
        s_BATTLE_UNIT & Unit = battle_units[Index];
        OldGameBridge::WriteBattleUnit([&State, Index] { FBattleUnit Empty; Empty.Source = State.Units[Index].Source; return Empty; }(), Unit);
        EXPECT_EQ(Unit.melee, 0);
    }
    OldGameBridge::WriteBattle(State);
    for(size_t Index = 0; Index < UnitsBefore.size(); Index++)
    {
        EXPECT_EQ(std::memcmp(&battle_units[Index], &UnitsBefore[Index], sizeof(s_BATTLE_UNIT)), 0) << "unit " << Index;
    }
    EXPECT_EQ(std::memcmp(battlefield, &FieldBefore, sizeof(FieldBefore)), 0);
    EXPECT_TRUE(std::equal(EnchantmentsBefore.begin(), EnchantmentsBefore.end(), combat_enchantments));
}


TEST(FOldGameBridgeBattle, ReadsWhatARealBattleHas)
{
    SKIP_WITHOUT_OLD_GAME();
    FOldGame::StartNewWorld(4711);
    FOldBattle Battle(Attacker, Defender);
    const int Shooter = Battle.Add(EUnitType::HighManBowmen, Attacker, {10, 10});
    const int Summoned = Battle.Add(EUnitType::PhantomWarriors, Defender, {12, 10});
    _UNITS[battle_units[Shooter].unit_idx].mutations = wq_Mithril | UM_UNDEAD;
    battle_units[Summoned].combat_effects = static_cast<int16_t>(bue_NoEffect | bue_Haste);
    combat_enchantments[PRAYER_ATTKR] = 1;
    FOldBattle::Update();

    const FBattleState State = OldGameBridge::ReadBattle();
    const FBattleUnit & Unit = State.Units[static_cast<size_t>(Shooter)];
    EXPECT_EQ(Unit.Source.Weapons, wq_Mithril);
    EXPECT_EQ(Unit.Source.Mutations, UM_UNDEAD);
    EXPECT_FALSE(Unit.Source.bIsSummoned);
    EXPECT_EQ(Unit.Values.Race, ERace::Death);
    EXPECT_EQ(Unit.Values.ToBlock, 1);
    EXPECT_EQ(Unit.Values.RangedType, rat_Bow);
    EXPECT_EQ(State.GetSideOf(Unit), EBattleSide::Attacker);

    const FBattleUnit & Other = State.Units[static_cast<size_t>(Summoned)];
    EXPECT_TRUE(Other.Source.bIsSummoned);
    EXPECT_EQ(Other.Effects, static_cast<uint32_t>(bue_NoEffect | bue_Haste));
    EXPECT_EQ(Other.Values.ToBlock, 0);
    EXPECT_EQ(State.GetSideOf(Other), EBattleSide::Defender);
}
