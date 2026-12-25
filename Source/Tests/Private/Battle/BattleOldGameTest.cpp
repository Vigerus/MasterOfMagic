// The rules against the old functions they replace, on random battles: the same results, the same battle and the same state of the generator.

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "AttackRules.h"
#include "BattleValues.h"
#include "DamageRules.h"
#include "OldGameBridge.h"
#include "RandomGenerator.h"

#include "MOM_DAT.h"
#include "MOX_DAT.h"
#include "STU_GARB.h"
#include "random.h"

#include "Combat.h"
#include "COMBINIT.h"
#include "UNITTYPE.h"

#include "BattleText.h"
#include "RandomOldBattle.h"
#include "Support/OldBattle.h"
#include "Support/OldGame.h"

using BattleFakes::DescribeDifference;
using BattleFakes::FRandomOldBattle;

namespace
{

// The original rolls the rest of an attack anew as long as it kills. With a high defense and few hits that can take it minutes, so the test gives up.
class FLimitedRandom final : public IRandom
{
public:
    explicit FLimitedRandom(uint32_t Seed) : Generator(Seed) {}

    int Roll(int Sides) override
    {
        Count++;
        return HasGivenUp() ? 1 : Generator.Roll(Sides);
    }

    bool HasGivenUp() const { return Count > 200000; }
    uint32_t GetState() const { return Generator.GetState(); }

private:
    FRandom Generator;
    int Count = 0;
};


class FBattleOldGameTest : public testing::Test
{
protected:
    void SetUp() override
    {
        SKIP_WITHOUT_OLD_GAME();
        FOldGame::StartNewWorld(4711);
        UnitTypes = OldGameBridge::MakeUnitTypeTable();
        Spells = OldGameBridge::MakeSpellTable();
        NoEndurance();
        // The neutral player has item 0 in all slots, so a hero who fights for monsters would get its moves three times. The bridge leaves that out.
        for(auto & Hero : _players[NEUTRAL_PLAYER_IDX].Heroes)
        {
            std::fill(std::begin(Hero.Items), std::end(Hero.Items), static_cast<int16_t>(ST_UNDEFINED));
        }
    }

    // The old code reads a flag it never set, which is true once in 65,536 times. This seed gives something else.
    static void NoEndurance() { Set_Stack_Garbage_Seed(1); }

    // The enchantments of the map change what a unit of the map is, so it is read again.
    void CompareMakeUnit(int16_t Slot)
    {
        s_BATTLE_UNIT Old;
        std::memset(&Old, 0, sizeof(Old));
        Load_Battle_Unit(Slot, &Old);
        const FBattleUnit New = BattleValues::MakeUnit(OldGameBridge::ReadBattleUnitSource(Slot), OldGameBridge::ReadBattleWorld(), Tables);
        ASSERT_EQ(DescribeDifference(New, OldGameBridge::ReadBattleUnit(Old)), "");
    }

    void CompareUpdate(FBattleState & New)
    {
        Calc_Battlefield_Bonuses(_combat_structure);
        BattleValues::UpdateSides(New);
        ASSERT_EQ(DescribeDifference(New, OldGameBridge::ReadBattle()), "") << "UpdateSides";
        for(size_t Index = 0; Index < New.Units.size(); Index++)
        {
            s_BATTLE_UNIT & Old = battle_units[Index];
            const int8_t MovesLeft = Old.movement_points;
            Battle_Unit_Regular_Stats(&Old);
            Battle_Unit_Special_Stats(&Old);
            Old.movement_points = MovesLeft;
            BattleValues::UpdateUnit(New, Index, Tables);
            NoEndurance();
            ASSERT_EQ(BattleValues::GetMoves(New, Index, Tables), Battle_Unit_Moves2(static_cast<int16_t>(Index)));
        }
        ASSERT_EQ(DescribeDifference(New, OldGameBridge::ReadBattle()), "") << "UpdateValues";
    }

    void StartRandomBattle(int UnitCount, bool bHasSpecials)
    {
        Battle.Start();
        for(int Count = 0; Count < UnitCount; Count++)
        {
            const int Index = Battle.AddAny();
            Battle.RandomizeBattleUnit(Index);
            if(bHasSpecials)
            {
                Battle.RandomizeSpecials(Index);
            }
        }
        NoEndurance();
        FOldBattle::Update();
        for(int Index = 0; Index < UnitCount; Index++)
        {
            battle_units[Index].movement_points = static_cast<int8_t>(Battle.Below(16));
            if(bHasSpecials)
            {
                Battle.RandomizeStrength(Index);
            }
        }
    }

    FUnitTypeTable UnitTypes;
    FSpellTable Spells;
    FRandom NoRandom;
    const FBattleTables Tables{UnitTypes, Spells};
    FRandomOldBattle Battle{20261224};
};

} // namespace


TEST_F(FBattleOldGameTest, MakeUnitForAllTypesLevelsAndWeapons)
{
    const int16_t Slot = _units_writable++;
    int Count = 0;
    for(int Type = 0; Type < NUM_UNIT_TYPES; Type++)
    {
        const bool bIsHero = (Type < NUM_HERO_TYPES);
        for(int Level = 0; Level <= UNIT_LEVEL_MAX; Level++)
        {
            for(int Weapons = wq_Normal; Weapons <= wq_Adamantium; Weapons++)
            {
                std::memset(&_UNITS[Slot], 0, sizeof(_UNITS[Slot]));
                _UNITS[Slot].type = static_cast<uint8_t>(Type);
                _UNITS[Slot].owner_idx = 1;
                Battle.RandomizeMapUnit(Slot, bIsHero ? 0 : -1);
                _UNITS[Slot].Level = static_cast<int8_t>(Level);
                _UNITS[Slot].mutations = static_cast<int8_t>(Weapons);
                _UNITS[Slot].enchantments = 0;
                _UNITS[Slot].Damage = 0;
                ASSERT_NO_FATAL_FAILURE(CompareMakeUnit(Slot)) << "level " << Level << " weapons " << Weapons;
                Count++;
            }
        }
    }
    EXPECT_EQ(Count, 198 * 9 * 4);
}


TEST_F(FBattleOldGameTest, MakeUnitForRandomUnits)
{
    const int16_t Slot = _units_writable++;
    int HeroCount = 0;
    int NegativeDamageCount = 0;
    int NoFiguresCount = 0;
    for(int Count = 0; Count < 20000; Count++)
    {
        const bool bIsHero = Battle.OneIn(2);
        std::memset(&_UNITS[Slot], 0, sizeof(_UNITS[Slot]));
        _UNITS[Slot].type = static_cast<uint8_t>(bIsHero ? Battle.Below(NUM_HERO_TYPES) : Battle.From(FST_NORM, NUM_UNIT_TYPES - 1));
        _UNITS[Slot].owner_idx = static_cast<int8_t>(bIsHero ? Battle.Below(5) : Battle.Below(6));
        Battle.RandomizeOverlandEnchantments();
        Battle.RandomizeMapUnit(Slot, bIsHero ? Battle.Below(NUM_HERO_SLOTS) : -1);
        ASSERT_NO_FATAL_FAILURE(CompareMakeUnit(Slot)) << "count " << Count;
        HeroCount += bIsHero ? 1 : 0;
        NegativeDamageCount += (_UNITS[Slot].Damage < 0) ? 1 : 0;
        NoFiguresCount += (BattleValues::MakeUnit(OldGameBridge::ReadBattleUnitSource(Slot), OldGameBridge::ReadBattleWorld(), Tables).Figures <= 0) ? 1 : 0;
    }
    EXPECT_GT(HeroCount, 9000);
    EXPECT_GT(NegativeDamageCount, 20);
    EXPECT_GT(NoFiguresCount, 100);
}


// Something is taken away or added in between, because the values keep things.
TEST_F(FBattleOldGameTest, UpdatesManyTimesInARow)
{
    for(int Count = 0; Count < 5000; Count++)
    {
        Battle.Start();
        const int UnitCount = Battle.From(2, 8);
        for(int Index = 0; Index < UnitCount; Index++)
        {
            Battle.RandomizeBattleUnit(Battle.AddAny());
            if(Battle.OneIn(4))
            {
                Battle.RandomizeSpecials(Index);
            }
        }
        for(int Round = 0; Round < 5; Round++)
        {
            FBattleState New = OldGameBridge::ReadBattle();
            ASSERT_NO_FATAL_FAILURE(CompareUpdate(New)) << "battle " << Count << " round " << Round;

            const int Changed = Battle.Below(UnitCount);
            s_BATTLE_UNIT & Unit = battle_units[Changed];
            Unit.enchantments &= Battle.PickBits(0xFFFFFFFF, 32);
            _UNITS[Unit.unit_idx].enchantments &= Battle.PickBits(0xFFFFFFFF, 32);
            Unit.combat_effects = static_cast<int16_t>(Battle.PickBits(0xFFFF, 4));
            Unit.status = static_cast<int8_t>(Battle.OneIn(3) ? Battle.From(bus_Recalled, bus_Gone) : bus_Active);
            Battle.RandomizeSides();
        }
    }
}


TEST_F(FBattleOldGameTest, ResistanceAndDefense)
{
    constexpr std::array Types = {-1, 0, 10, 20, 30, 31, 32, 33, 38, 100, 101, 102, 103, 104, 105};
    FRandom Generator;
    for(int Count = 0; Count < 3000; Count++)
    {
        StartRandomBattle(4, true);
        const FBattleState New = OldGameBridge::ReadBattle();
        for(size_t Index = 0; Index < New.Units.size(); Index++)
        {
            const s_BATTLE_UNIT & Old = battle_units[Index];
            for(int Realm = sbr_NONE; Realm <= sbr_Arcane; Realm++)
            {
                ASSERT_EQ(DamageRules::GetResistance(New.Units[Index], Realm), Combat_Effective_Resistance(Old, static_cast<int16_t>(Realm)));

                const int Modifier = Battle.From(-10, 5);
                Generator.SetState(Get_Random_Seed());
                ASSERT_EQ(DamageRules::RollResistance(New.Units[Index], Modifier, Realm, Generator), Combat_Resistance_Check(Old, static_cast<int16_t>(Modifier), static_cast<int16_t>(Realm)));
                ASSERT_EQ(Generator.GetState(), Get_Random_Seed());

                const FAttackKind Attack{Types[static_cast<size_t>(Battle.Below(static_cast<int>(Types.size())))], Realm, Battle.PickBits(0x7FFF, 4), Battle.PickBits(0x7FFF, 4)};
                ASSERT_EQ(DamageRules::GetDefense(New.Units[Index], Attack), Battle_Unit_Defense_Special(static_cast<int16_t>(Index), static_cast<int16_t>(Attack.Type),
                    static_cast<int16_t>(Attack.Immunities), static_cast<int16_t>(Attack.Attributes), static_cast<int16_t>(Realm)));
            }
        }
    }
}


TEST_F(FBattleOldGameTest, SpellDamage)
{
    std::vector<ESpell> DamageSpells;
    for(size_t Index = 0; Index < Spells.size(); Index++)
    {
        if((Spells[Index].Category == scc_Direct_Damage_Fixed) || (Spells[Index].Category == scc_Direct_Damage_Variable))
        {
            DamageSpells.push_back(static_cast<ESpell>(Index));
        }
    }
    ASSERT_GE(DamageSpells.size(), 10u);
    DamageSpells.insert(DamageSpells.end(), {ESpell::FlameStrike, ESpell::Fireball});

    std::map<ESpell, int> KillCounts;
    int64_t Total = 0;
    for(int Count = 0; Count < 4000; Count++)
    {
        StartRandomBattle(4, Battle.OneIn(2));
        const FBattleState State = OldGameBridge::ReadBattle();
        for(const ESpell Spell : DamageSpells)
        {
            const int Index = Battle.Below(4);
            const int Strength = Battle.OneIn(2) ? 0 : Battle.From(1, 50);
            const uint32_t Seed = Get_Random_Seed();
            FRandom Generator(Seed);
            const int New = DamageRules::RollSpell(State.Units[static_cast<size_t>(Index)], Spell, Strength, Tables, Generator);

            std::array<int16_t, 3> Old = {};
            Compute_Battle_Unit_Damage_From_Spell(static_cast<uint16_t>(ToIndex(Spell)), static_cast<uint16_t>(Index), Old.data(), static_cast<int16_t>(Strength));
            ASSERT_EQ(New, Old[0]) << "spell " << ToIndex(Spell) << " count " << Count;
            ASSERT_EQ(Generator.GetState(), Get_Random_Seed()) << "spell " << ToIndex(Spell) << " count " << Count;
            KillCounts[Spell] += (New > State.Units[static_cast<size_t>(Index)].Values.Hits) ? 1 : 0;
            Total += New;
        }
        ASSERT_EQ(DescribeDifference(State, OldGameBridge::ReadBattle()), "");
    }
    for(const auto & [Spell, KillCount] : KillCounts)
    {
        EXPECT_GT(KillCount, 20) << "spell " << ToIndex(Spell);
    }
    EXPECT_GT(Total, 10000);
}


TEST_F(FBattleOldGameTest, DamageAndHealing)
{
    std::map<EBattleUnitState, int> States;
    int RevivedCount = 0;
    int ExtraHitsCount = 0;
    for(int Count = 0; Count < 20000; Count++)
    {
        StartRandomBattle(3, false);
        FBattleState New = OldGameBridge::ReadBattle();
        for(int Step = 0; Step < 6; Step++)
        {
            const int Index = Battle.Below(3);
            const size_t NewIndex = static_cast<size_t>(Index);
            if(New.Units[NewIndex].State != EBattleUnitState::Active)
            {
                continue;
            }
            if(Battle.OneIn(2))
            {
                std::array<int16_t, 3> Damage = {};
                for(int16_t & Kind : Damage)
                {
                    Kind = static_cast<int16_t>(Battle.OneIn(2) ? Battle.Below(Battle.OneIn(5) ? 300 : 20) : 0);
                }
                Damage = Battle.OneIn(20) ? std::array<int16_t, 3>{-5, -5, -5} : Damage;
                Battle_Unit_Commit_Damage(static_cast<int16_t>(Index), Damage.data());
                DamageRules::Apply(New.Units[NewIndex], FDamage{Damage[0], Damage[1], Damage[2]});
                States[New.Units[NewIndex].State]++;
            }
            else
            {
                const int Figures = New.Units[NewIndex].Figures;
                const int ExtraHits = New.Units[NewIndex].ExtraHits;
                const int Amount = Battle.OneIn(10) ? Battle.Below(300) : Battle.Below(12);
                const bool bIsStolen = Battle.OneIn(2);
                Battle_Unit_Heal(static_cast<int16_t>(Index), static_cast<int16_t>(Amount), bIsStolen ? 1 : 0);
                DamageRules::Heal(New, NewIndex, Amount, bIsStolen, Tables);
                RevivedCount += (New.Units[NewIndex].Figures > Figures) ? 1 : 0;
                ExtraHitsCount += (New.Units[NewIndex].ExtraHits != ExtraHits) ? 1 : 0;
            }
            ASSERT_EQ(DescribeDifference(New, OldGameBridge::ReadBattle()), "") << "battle " << Count << " step " << Step;
            if(New.Units[NewIndex].Values.Hits < 1)
            {
                break;      // the old code would divide by 0
            }
        }
    }
    EXPECT_GT(States[EBattleUnitState::Active], 1000);
    EXPECT_GT(States[EBattleUnitState::Dead], 1000);
    EXPECT_GT(States[EBattleUnitState::Drained], 1000);
    EXPECT_GT(States[EBattleUnitState::Gone], 1000);
    EXPECT_GT(RevivedCount, 1000);
    EXPECT_GT(ExtraHitsCount, 1000);
}


namespace
{

// Counts what the attacks had, so the test can show that nothing is missing.
class FAttackCounts
{
public:
    void Add(const FBattleState & State, size_t AttackerIndex, size_t DefenderIndex, bool bShoots, const FAttackResult & Result)
    {
        const FBattleUnit & Attacker = State.Units[AttackerIndex];
        const FBattleUnit & Defender = State.Units[DefenderIndex];
        const uint32_t Added = bShoots ? Attacker.Values.RangedAttributes : Attacker.Values.MeleeAttributes;
        const int Strength = bShoots ? Attacker.Values.Ranged : Attacker.Values.Melee;
        const uint32_t Immunities = Defender.Values.Immunities;
        const bool bHurts = (Result.Defender.GetTotal() > 0) && (Strength > 0);
        Counts["shots"] += bShoots ? 1 : 0;
        Counts["strikes"] += bShoots ? 0 : 1;
        Counts["impossible shots"] += (Result.Defender.Normal < 0) ? 1 : 0;
        if(!bHurts)
        {
            Counts["nothing happens"]++;
            return;
        }
        for(uint32_t Bit = 0; Bit < 15; Bit++)
        {
            constexpr uint32_t NotOfUnits = _noeffect100 | Att_AREAFLAG | Att_DMGLIMIT;
            if(((NotOfUnits >> Bit) & 1) != 0)
            {
                continue;
            }
            const bool bIsInnate = ((Attacker.Values.Attributes >> Bit) & 1) != 0;
            const bool bIsAdded = ((Added >> Bit) & 1) != 0;
            const std::string Name = "attribute " + std::to_string(Bit);
            if((Immunities & USA_IMMUNITY_MAGIC) == 0)
            {
                Counts[Name + " innate"] += bIsInnate ? 1 : 0;
                Counts[Name + " added"] += bIsAdded ? 1 : 0;
            }
        }
        for(uint32_t Bit = 0; Bit < 16; Bit++)
        {
            Counts["effect of defender " + std::to_string(Bit)] += ((Defender.Effects >> Bit) & 1) != 0 ? 1 : 0;
            Counts["effect of attacker " + std::to_string(Bit)] += ((Attacker.Effects >> Bit) & 1) != 0 ? 1 : 0;
            Counts["immunity " + std::to_string(Bit)] += ((Immunities >> Bit) & 1) != 0 ? 1 : 0;
        }
        for(uint32_t Bit = 0; Bit < 32; Bit++)
        {
            Counts["enchantment of defender " + std::to_string(Bit)] += ((Defender.GetAllEnchantments() >> Bit) & 1) != 0 ? 1 : 0;
        }
        Counts["type of attacker " + std::to_string(Attacker.Values.RangedType)]++;
        Counts["type of defender " + std::to_string(Defender.Values.RangedType)]++;
        Counts["creates undead"] += ((Attacker.Values.Abilities & UA_CREATEUNDEAD) != 0) ? 1 : 0;
        Counts["long range"] += (bShoots && ((Attacker.Values.Abilities & UA_LONGRANGE) != 0)) ? 1 : 0;
        Counts["immolation"] += ((Attacker.Values.SpellAbilities & USA_IMMOLATION) != 0) ? 1 : 0;
        Counts["fear"] += ((Attacker.Values.SpellAbilities & USA_CAUSEFEAR) != 0) ? 1 : 0;
        Counts["blur"] += (State.GetSide(State.GetSideOf(Defender)).Get(EBattleEnchantment::Blur) > 0) ? 1 : 0;
        Counts["wall"] += State.Field.bHasWalls && FBattleField::IsInTown(Defender.Square) && !FBattleField::IsInTown(Attacker.Square) ? 1 : 0;
        Counts["strikes back"] += (Result.Attacker.GetTotal() > 0) ? 1 : 0;
        Counts["drained"] += (Result.Defender.Drained > 0) ? 1 : 0;
        Counts["irreversible"] += (Result.Defender.Irreversible > 0) ? 1 : 0;
    }

    void Add(const std::string & Name) { Counts[Name]++; }

    void ExpectAll(int Least) const
    {
        for(const auto & [Name, Count] : Counts)
        {
            EXPECT_GE(Count, Least) << Name;
        }
    }

    size_t GetKindCount() const { return Counts.size(); }

private:
    std::map<std::string, int> Counts;
};

} // namespace


// Without the drawing, so without Battle_Unit_Attack(). For that see BattleAttackScreenTest.cpp.
TEST_F(FBattleOldGameTest, Attacks)
{
    constexpr int AttackCount = 100000;
    FAttackCounts Counts;
    int Done = 0;
    int GivenUpCount = 0;
    while(Done < AttackCount)
    {
        const int UnitCount = Battle.From(2, 7);
        StartRandomBattle(UnitCount, !Battle.OneIn(4));
        for(int Attack = 0; Attack < 12; Attack++)
        {
            const int Attacker = Battle.Below(UnitCount);
            const int Defender = (Attacker + 1 + Battle.Below(UnitCount - 1)) % UnitCount;
            const bool bShoots = Battle.OneIn(2);
            const bool bIsUnclear = bShoots && (UnitCount <= 3) && ((battle_units[Attacker].combat_effects & bue_Haste) != 0);
            if((battle_units[Attacker].status != bus_Active) || (battle_units[Defender].status != bus_Active) || bIsUnclear)
            {
                continue;
            }
            Battle.RandomizeSquares(Attacker, Defender);
            const FBattleState Before = OldGameBridge::ReadBattle();
            FBattleState New = Before;
            const size_t AttackerIndex = static_cast<size_t>(Attacker);
            const size_t DefenderIndex = static_cast<size_t>(Defender);

            FLimitedRandom Generator(Get_Random_Seed());
            ASSERT_EQ(static_cast<int>(AttackRules::GetShotObstacle(New, AttackerIndex, DefenderIndex)), Check_Attack_Ranged(static_cast<int16_t>(Attacker), static_cast<int16_t>(Defender)));
            const FAttackResult Result = AttackRules::Roll(New, AttackerIndex, DefenderIndex, bShoots, Tables, Generator);
            if(Generator.HasGivenUp())
            {
                GivenUpCount++;
                break;
            }

            std::array<int16_t, 3> ToDefender = {};
            std::array<int16_t, 3> ToAttacker = {};
            Battle_Unit_Attack_Target(static_cast<int16_t>(Attacker), static_cast<int16_t>(Defender), ToDefender.data(), ToAttacker.data(), bShoots ? 1 : 0, 1);
            const FAttackResult Old{{ToDefender[0], ToDefender[1], ToDefender[2]}, {ToAttacker[0], ToAttacker[1], ToAttacker[2]}};
            ASSERT_TRUE(Result == Old) << "attack " << Done << " new " << Result.Defender.GetTotal() << " and " << Result.Attacker.GetTotal()
                << ", old " << Old.Defender.GetTotal() << " and " << Old.Attacker.GetTotal() << " shoots " << bShoots;
            ASSERT_EQ(Generator.GetState(), Get_Random_Seed()) << "attack " << Done;
            ASSERT_EQ(DescribeDifference(New, OldGameBridge::ReadBattle()), "") << "attack " << Done;
            Counts.Add(Before, AttackerIndex, DefenderIndex, bShoots, Result);
            if(New.Units[AttackerIndex].State != EBattleUnitState::Active)
            {
                Counts.Add("burned to death");
            }

            DamageRules::Apply(New.Units[DefenderIndex], Result.Defender);
            DamageRules::Apply(New.Units[AttackerIndex], Result.Attacker);
            Battle_Unit_Commit_Damage(static_cast<int16_t>(Defender), ToDefender.data());
            Battle_Unit_Commit_Damage(static_cast<int16_t>(Attacker), ToAttacker.data());
            ASSERT_EQ(DescribeDifference(New, OldGameBridge::ReadBattle()), "") << "after attack " << Done;
            Done++;
        }
    }
    Counts.ExpectAll(50);
    EXPECT_EQ(Counts.GetKindCount(), 162u);
    EXPECT_LT(GivenUpCount, 20);
}
