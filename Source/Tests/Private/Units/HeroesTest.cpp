#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "HeroDefs.h"
#include "HeroCreation.h"
#include "HeroUtils.h"
#include "IWizards.h"
#include "UnitDefs.h"

#include "Units/HeroesFakes.h"

using namespace HeroFakes;

namespace
{

using EPicks = FHeroTypeInfo::EPicks;
using EClass = EHeroClass;

constexpr size_t RolledWizardCount = 5;

// The dice for the abilities
enum EDie
{
    Leadership = 1,
    Legendary,
    Armsmaster,
    Blademaster,
    Might,
    Constitution,
    ArcanePower,
    Prayermaster,
    CastingSkill,
    Noble,
    Charmed,
    Lucky,
    Agility,
    Sage
};

class FHeroesTest : public testing::Test
{
protected:
    void SetUp() override
    {
        for(int Realm = 0; Realm < NUM_MAGIC_TYPES; Realm++)
        {
            Wizards->AddBook(Merlin, Realm);
        }
    }

    FUnitTypeInfo & UnitType(EUnitType Type) { return UnitTypes[static_cast<size_t>(ToIndex(Type))]; }
    FHeroTypeInfo & HeroType(EUnitType Type) { return HeroTypes[static_cast<size_t>(ToIndex(Type))]; }

    // The hero of Merlin after Roll(), when only this type has random picks
    FHero RollOne(EUnitType Type, EPicks Picks, const std::vector<int> & Dice, int PickCount)
    {
        HeroType(Type).Picks = Picks;
        HeroType(Type).PickCount = PickCount;
        std::vector<int> AllDice;
        for(size_t Wizard = 0; Wizard < RolledWizardCount; Wizard++)
        {
            AllDice.insert(AllDice.end(), Dice.begin(), Dice.end());
        }
        Dices.Expect(AllDice);
        Roll();
        EXPECT_TRUE(Dices.IsUsedUp());
        EXPECT_EQ(Dices.GetAsked(), std::vector<int>(AllDice.size(), 14));
        return *Rosters[0].Find(Type);
    }

    void Roll() { Rosters = RollHeroes(2, UnitTypes, HeroTypes, Dices); }

    std::optional<EUnitType> Pick(EClass Class, bool bIsFree, int Fame, const std::vector<int> & Rolls)
    {
        Dices.Expect(Rolls);
        const std::optional<EUnitType> Type = HeroUtils::PickRandom(Rosters[0].GetCandidates(), Class, Wizards->Get(Merlin),
            bIsFree ? std::nullopt : std::optional(Fame), UnitTypes, Dices);
        EXPECT_TRUE(Dices.IsUsedUp());
        return Type;
    }

    FUnitTypeTable UnitTypes = FUnitTypeTable(NUM_HERO_TYPES);
    FHeroTypeTable HeroTypes = FHeroTypeTable(NUM_HERO_TYPES);
    const FSpellTable Spells;
    FIdGenerator Ids;
    const std::unique_ptr<IWizards> Wizards = CreateWizards(Spells, Ids);
    const FWizardId Merlin = Wizards->Add(FWizard());
    FScriptedRandom Dices;
    std::vector<FHeroRoster> Rosters;     // the first one is that of Merlin
};

constexpr EUnitType Dwarf = EUnitType::HeroDwarf;

FHero MakeHero(EUnitType Type, FUnitId Unit = FUnitId())
{
    FHero Hero;
    Hero.Type = Type;
    Hero.Unit = Unit;
    return Hero;
}

std::vector<uint8_t> Save(FHeroRoster Roster)
{
    FArchive Archive;
    Archive.Block("Heroes", 1, [&] { Archive << Roster; });
    return Archive.GetData();
}

std::optional<FHeroRoster> Load(const std::vector<uint8_t> & Data)
{
    FArchive Archive(Data);
    FHeroRoster Roster;
    Archive.Block("Heroes", 1, [&] { Archive << Roster; });
    return Archive.HasError() ? std::nullopt : std::optional(Roster);
}

} // namespace


TEST_F(FHeroesTest, RollCopiesWhatTheTypeHas)
{
    HeroType(Dwarf).Abilities = HSA_MIGHT | HSA_FEMALE;
    HeroType(Dwarf).CastingSkill = 3;
    HeroType(Dwarf).Spells = {ESpell::Web, ESpell::Bless, ESpell::None, ESpell::None};
    HeroType(Dwarf).Names = {"Brax", "Gunther"};
    Roll();

    const FHero Hero = *Rosters[0].Find(Dwarf);
    EXPECT_EQ(Hero.Level, 0);
    EXPECT_EQ(Hero.Abilities, static_cast<uint32_t>(HSA_MIGHT | HSA_FEMALE));
    EXPECT_EQ(Hero.CastingSkill, 3);
    EXPECT_EQ(Hero.Spells, HeroType(Dwarf).Spells);
    EXPECT_EQ(Hero.Name, "Brax");
    EXPECT_EQ((*Rosters[1].Find(Dwarf)).Name, "Gunther");
    EXPECT_EQ(Dices.GetAsked().size(), 0u);
}


TEST_F(FHeroesTest, RollUsesTheNumbersOfFiveWizards)
{
    HeroType(Dwarf).PickCount = 1;
    Dices.Expect({Leadership, Might, Noble, Sage, Charmed});
    Roll();
    EXPECT_TRUE(Dices.IsUsedUp());
    EXPECT_EQ((*Rosters[0].Find(Dwarf)).Abilities, static_cast<uint32_t>(HSA_LEADERSHIP));
    EXPECT_EQ((*Rosters[1].Find(Dwarf)).Abilities, static_cast<uint32_t>(HSA_MIGHT));
}


TEST_F(FHeroesTest, EveryDieGivesItsAbilityAndThenTheSuperOne)
{
    const std::vector<std::pair<EDie, std::pair<uint32_t, uint32_t>>> Expected =
    {
        {Leadership, {HSA_LEADERSHIP, HSA_LEADERSHIP2}},
        {Legendary, {HSA_LEGENDARY, HSA_LEGENDARY2}},
        {Armsmaster, {HSA_ARMSMASTER, HSA_ARMSMASTER2}},
        {Blademaster, {HSA_BLADEMASTER, HSA_BLADEMASTER2}},
        {Might, {HSA_MIGHT, HSA_MIGHT2}},
        {Constitution, {HSA_CONSTITUTION, HSA_CONSTITUTION2}},
        {Prayermaster, {HSA_PRAYERMASTER, HSA_PRAYERMASTER2}},
        {Agility, {HSA_AGILITY, HSA_AGILITY2}},
        {Sage, {HSA_SAGE, HSA_SAGE2}}
    };
    for(const auto & [Die, Ability] : Expected)
    {
        EXPECT_EQ(RollOne(Dwarf, EPicks::Any, {Die}, 1).Abilities, Ability.first) << Die;
        EXPECT_EQ(RollOne(Dwarf, EPicks::Any, {Die, Die}, 2).Abilities, Ability.second) << Die;
        // A third time costs nothing.
        EXPECT_EQ(RollOne(Dwarf, EPicks::Any, {Die, Die, Die, Noble}, 3).Abilities, Ability.second | HSA_NOBLE) << Die;
    }
}


TEST_F(FHeroesTest, SomeAbilitiesHaveNoSuperOne)
{
    EXPECT_EQ(RollOne(Dwarf, EPicks::Any, {Noble, Noble, Charmed, Charmed, Might}, 3).Abilities, static_cast<uint32_t>(HSA_NOBLE | HSA_CHARMED | HSA_MIGHT));
    const FHero Caster = RollOne(Dwarf, EPicks::Any, {CastingSkill, CastingSkill, CastingSkill}, 3);
    EXPECT_EQ(Caster.CastingSkill, 3);
    EXPECT_EQ(Caster.Abilities, 0u);
}


TEST_F(FHeroesTest, WarriorsAndMagesHaveTheirOwnAbilities)
{
    const FHero Warrior = RollOne(Dwarf, EPicks::Warrior, {ArcanePower, Prayermaster, CastingSkill, Sage, Leadership}, 1);
    EXPECT_EQ(Warrior.Abilities, static_cast<uint32_t>(HSA_LEADERSHIP));
    EXPECT_EQ(Warrior.CastingSkill, 0);

    const FHero Mage = RollOne(Dwarf, EPicks::Mage,
        {Leadership, Legendary, Armsmaster, Blademaster, Might, Constitution, Agility, CastingSkill, ArcanePower, Prayermaster, Sage}, 4);
    EXPECT_EQ(Mage.Abilities, static_cast<uint32_t>(HSA_ARCANE_POWER | HSA_PRAYERMASTER | HSA_SAGE));
    EXPECT_EQ(Mage.CastingSkill, 1);
}


TEST_F(FHeroesTest, LuckyGoesOnIntoAgility)
{
    EXPECT_EQ(RollOne(Dwarf, EPicks::Any, {Lucky}, 1).Abilities, static_cast<uint32_t>(HSA_LUCKY));
    EXPECT_EQ(RollOne(Dwarf, EPicks::Any, {Lucky}, 2).Abilities, HSA_LUCKY | HSA_AGILITY);
    EXPECT_EQ(RollOne(Dwarf, EPicks::Warrior, {Lucky, Lucky}, 3).Abilities, static_cast<uint32_t>(HSA_LUCKY | HSA_AGILITY2));
    EXPECT_EQ(RollOne(Dwarf, EPicks::Mage, {Lucky, Lucky, Sage}, 2).Abilities, static_cast<uint32_t>(HSA_LUCKY | HSA_SAGE));
}


TEST_F(FHeroesTest, SomeHeroesCanNotHaveEverything)
{
    EXPECT_EQ(RollOne(EUnitType::HeroChosen, EPicks::Any, {Noble, Charmed}, 1).Abilities, static_cast<uint32_t>(HSA_CHARMED));
    HeroType(EUnitType::HeroChosen).PickCount = 0;

    UnitType(Dwarf).Immunities = USA_IMMUNITY_MAGIC;
    EXPECT_EQ(RollOne(Dwarf, EPicks::Any, {Charmed, Noble}, 1).Abilities, static_cast<uint32_t>(HSA_NOBLE));
    HeroType(Dwarf).PickCount = 0;

    // The original means the Elven Archer.
    EXPECT_EQ(RollOne(EUnitType::HeroKnight, EPicks::Any, {ArcanePower, Noble}, 1).Abilities, static_cast<uint32_t>(HSA_NOBLE));
    HeroType(EUnitType::HeroKnight).PickCount = 0;
    EXPECT_EQ(RollOne(EUnitType::HeroElvenArcher, EPicks::Any, {ArcanePower}, 1).Abilities, static_cast<uint32_t>(HSA_ARCANE_POWER));
}


TEST_F(FHeroesTest, SuperArcanePowerNeedsAMagicAttack)
{
    for(const auto & [RangedType, bHasSuper] : std::vector<std::pair<int, bool>>{{0, false}, {20, false}, {30, false}, {31, true}, {38, true}, {39, false}})
    {
        UnitType(Dwarf).RangedType = RangedType;
        // Without it the pick is lost all the same.
        const uint32_t Expected = bHasSuper ? HSA_ARCANE_POWER2 : HSA_ARCANE_POWER;
        EXPECT_EQ(RollOne(Dwarf, EPicks::Mage, {ArcanePower, ArcanePower}, 2).Abilities, Expected) << RangedType;
    }
}


TEST(FHeroRoster, AHeroIsInOneListOnly)
{
    FHeroRoster Roster({MakeHero(Dwarf), MakeHero(EUnitType::HeroKnight)});
    Roster.Hire(EUnitType::HeroKnight, FUnitId(7));
    ASSERT_EQ(Roster.GetHeroes().size(), 1u);
    EXPECT_EQ(Roster.GetHeroes()[0], MakeHero(EUnitType::HeroKnight, FUnitId(7)));
    ASSERT_EQ(Roster.GetCandidates().size(), 1u);
    EXPECT_EQ(Roster.GetCandidates()[0].Type, Dwarf);

    Roster.Kill(EUnitType::HeroKnight, "Torin", 3, 130);
    EXPECT_TRUE(Roster.GetHeroes().empty());
    ASSERT_EQ(Roster.GetDead().size(), 1u);
    EXPECT_EQ(Roster.GetDead()[0].Name, "Torin");
    EXPECT_EQ(Roster.GetDead()[0].Level, 3);
    EXPECT_EQ(Roster.GetDead()[0].Experience, 130);
    EXPECT_FALSE(Roster.GetDead()[0].Unit.IsValid());

    Roster.Resurrect(EUnitType::HeroKnight, FUnitId(8));
    EXPECT_TRUE(Roster.GetDead().empty());
    EXPECT_EQ(Roster.GetHeroes()[0].Unit, FUnitId(8));

    Roster.Dismiss(EUnitType::HeroKnight, "Torin", 4, 200);
    EXPECT_TRUE(Roster.GetHeroes().empty());
    ASSERT_EQ(Roster.GetCandidates().size(), 2u);
    EXPECT_EQ(Roster.Find(EUnitType::HeroKnight)->Level, 4);

    Roster.Lose(EUnitType::HeroKnight);
    EXPECT_EQ(Roster.Find(EUnitType::HeroKnight), nullptr);
    EXPECT_NE(Roster.Find(Dwarf), nullptr);
}


TEST(FHeroRoster, IsInTheOrderOfTheTypes)
{
    FHeroRoster Roster({MakeHero(Dwarf), MakeHero(EUnitType::HeroKnight), MakeHero(EUnitType::HeroNecromancer)});
    for(const EUnitType Type : {EUnitType::HeroNecromancer, Dwarf, EUnitType::HeroKnight})
    {
        Roster.Hire(Type, FUnitId(static_cast<uint32_t>(ToIndex(Type) + 1)));
    }
    for(const EUnitType Type : {EUnitType::HeroKnight, EUnitType::HeroNecromancer, Dwarf})
    {
        Roster.Kill(Type, "", 0, 0);
    }
    const std::span<const FHero> Dead = Roster.GetDead();
    EXPECT_TRUE(std::is_sorted(Dead.begin(), Dead.end(), [](const FHero & A, const FHero & B) { return A.Type < B.Type; }));
}


TEST_F(FHeroesTest, PickRandomRollsWithinTheClass)
{
    Roll();
    const auto AsType = [](int Index) { return std::optional(static_cast<EUnitType>(Index)); };
    EXPECT_EQ(Pick(EClass::Any, true, 0, {34}), AsType(33));
    EXPECT_EQ(Dices.GetAsked(), std::vector<int>{34});
    EXPECT_EQ(Pick(EClass::Hero, true, 0, {24}), AsType(23));
    EXPECT_EQ(Dices.GetAsked(), std::vector<int>{24});
    EXPECT_EQ(Pick(EClass::Champion, true, 0, {1}), AsType(24));
    EXPECT_EQ(Pick(EClass::Champion, true, 0, {10}), AsType(33));
    EXPECT_EQ(Dices.GetAsked(), std::vector<int>{10});
}


TEST_F(FHeroesTest, PickRandomTakesOnlyCandidates)
{
    Roll();
    Rosters[0].Lose(static_cast<EUnitType>(3));
    Rosters[0].Hire(static_cast<EUnitType>(4), FUnitId(1));
    EXPECT_EQ(Pick(EClass::Hero, false, 0, {4, 5, 6}), std::optional(static_cast<EUnitType>(5)));
}


TEST_F(FHeroesTest, FameDecidesUnlessTheHeroIsFree)
{
    Roll();
    UnitType(Dwarf).Cost = 250;
    const std::vector<int> TenTimes(10, 1);
    EXPECT_EQ(Pick(EClass::Hero, false, 15, {1}), std::optional(Dwarf));
    EXPECT_EQ(Pick(EClass::Hero, false, 14, TenTimes), std::nullopt);
    EXPECT_EQ(Pick(EClass::Hero, true, 0, {1}), std::optional(Dwarf));

    UnitType(Dwarf).Cost = 2200;
    EXPECT_EQ(Pick(EClass::Hero, true, 1000, std::vector<int>(100, 1)), std::nullopt);
}


TEST_F(FHeroesTest, SomeHeroesNeedABook)
{
    Roll();
    FWizard Changed = Wizards->Get(Merlin);
    const std::vector<std::pair<EUnitType, int>> Needed =
    {
        {EUnitType::HeroPriestess, sbr_Life}, {EUnitType::HeroPaladin, sbr_Life},
        {EUnitType::HeroBlackKnight, sbr_Death}, {EUnitType::HeroNecromancer, sbr_Death}
    };
    for(const auto & [Type, Realm] : Needed)
    {
        Changed.Books = {1, 1, 1, 1, 1};
        Changed.Books[static_cast<size_t>(Realm)] = 0;
        Wizards->Overwrite(Changed);
        // Refused, then the Knight, who needs none
        EXPECT_EQ(Pick(EClass::Any, true, 0, {ToIndex(Type) + 1, ToIndex(EUnitType::HeroKnight) + 1}), std::optional(EUnitType::HeroKnight));

        Changed.Books = {};
        Changed.Books[static_cast<size_t>(Realm)] = 1;
        Wizards->Overwrite(Changed);
        EXPECT_EQ(Pick(EClass::Any, true, 0, {ToIndex(Type) + 1}), std::optional(Type));
    }
}


TEST_F(FHeroesTest, WithoutAChampionThereIsOneMoreTry)
{
    Roll();
    Rosters[0].Lose(EUnitType::HeroKnight);
    const int Knight = ToIndex(EUnitType::HeroKnight) - ToIndex(EUnitType::HeroUnknown) + 1;

    std::vector<int> Rolls(10, Knight);
    Rolls.push_back(1);
    EXPECT_EQ(Pick(EClass::Champion, false, 0, Rolls), std::optional(Dwarf));
    EXPECT_EQ(Dices.GetAsked().back(), 34);

    Rolls.back() = ToIndex(EUnitType::HeroKnight) + 1;
    EXPECT_EQ(Pick(EClass::Champion, false, 0, Rolls), std::nullopt);

    Rolls = std::vector<int>(100, Knight);
    Rolls.push_back(2);
    EXPECT_EQ(Pick(EClass::Champion, true, 0, Rolls), std::optional(static_cast<EUnitType>(1)));
}


TEST(FHeroSlots, DependOnTheTypeOfHero)
{
    using FSlots = std::array<int, NUM_HERO_ITEM_SLOTS>;
    EXPECT_EQ(HeroUtils::GetItemSlots(ht_Warrior), (FSlots{ist_Sword_Slot, ist_Armor_Slot, ist_Misc_Slot}));
    EXPECT_EQ(HeroUtils::GetItemSlots(ht_Archer), (FSlots{ist_Bow_Slot, ist_Armor_Slot, ist_Misc_Slot}));
    EXPECT_EQ(HeroUtils::GetItemSlots(ht_Battlecaster), (FSlots{ist_SwordStaff_Slot, ist_Armor_Slot, ist_Misc_Slot}));
    EXPECT_EQ(HeroUtils::GetItemSlots(ht_Mage), (FSlots{ist_Staff_Slot, ist_Misc_Slot, ist_Misc_Slot}));
}


TEST(FHeroRoster, LoadsWhatWasSaved)
{
    FHero Hero = MakeHero(EUnitType::HeroChosen, FUnitId(3));
    Hero.Name = "Brax";
    Hero.Abilities = HSA_AGILITY | HSA_MIGHT;
    Hero.CastingSkill = 7;
    Hero.Spells = {ESpell::Web, ESpell::DemonLord, ESpell::None, ESpell::Bless};
    Hero.Level = 5;
    Hero.Experience = 321;
    const FHeroRoster Roster({MakeHero(Dwarf)}, {Hero}, {MakeHero(EUnitType::HeroKnight)});
    const std::vector<uint8_t> Data = Save(Roster);
    EXPECT_EQ(Load(Data), std::optional(Roster));
    for(size_t Size = 0; Size < Data.size(); Size++)
    {
        EXPECT_FALSE(Load(std::vector<uint8_t>(Data.begin(), Data.begin() + static_cast<std::ptrdiff_t>(Size)))) << Size;
    }
}


TEST(FHeroRoster, RefusesImpossibleValues)
{
    // As Serialize() writes it, without the checks
    const auto CanLoad = [](std::vector<FHero> Heroes, std::vector<FHero> Candidates)
    {
        std::vector<FHero> Dead;
        FArchive Archive;
        Archive.Block("Heroes", 1, [&] { Archive << Heroes << Candidates << Dead; });
        return Load(Archive.GetData()).has_value();
    };
    EXPECT_TRUE(CanLoad({MakeHero(Dwarf, FUnitId(1))}, {MakeHero(EUnitType::HeroKnight)}));
    EXPECT_FALSE(CanLoad({MakeHero(Dwarf, FUnitId(1))}, {MakeHero(Dwarf)}));
    EXPECT_FALSE(CanLoad({MakeHero(Dwarf)}, {}));
    EXPECT_FALSE(CanLoad({}, {MakeHero(EUnitType::BarbarianSwordsmen)}));
    for(const auto & [Level, bIsPossible] : std::vector<std::pair<int, bool>>{{-1, false}, {0, true}, {8, true}, {9, false}})
    {
        FHero Hero = MakeHero(Dwarf);
        Hero.Level = Level;
        EXPECT_EQ(CanLoad({}, {Hero}), bIsPossible) << Level;
    }
}
