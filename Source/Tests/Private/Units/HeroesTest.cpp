#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "HeroDefs.h"
#include "IHeroes.h"
#include "IWizards.h"
#include "UnitDefs.h"

#include "Units/HeroesFakes.h"

using namespace HeroFakes;

namespace
{

using EPicks = FHeroTypeInfo::EPicks;
using EClass = IHeroes::EClass;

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
        Heroes->Roll();
        EXPECT_TRUE(Dices.IsUsedUp());
        EXPECT_EQ(Dices.GetAsked(), std::vector<int>(AllDice.size(), 14));
        return Heroes->Get(Merlin, Type);
    }

    void SetState(EUnitType Type, EHeroState State, FWizardId Wizard)
    {
        FHero Hero = Heroes->Get(Wizard, Type);
        Hero.State = State;
        Heroes->Set(Wizard, Type, Hero);
    }

    std::optional<EUnitType> Pick(EClass Class, bool bIsFree, int Fame, const std::vector<int> & Rolls)
    {
        Dices.Expect(Rolls);
        const std::optional<EUnitType> Type = Heroes->PickRandom(Merlin, Class, bIsFree, Fame);
        EXPECT_TRUE(Dices.IsUsedUp());
        return Type;
    }

    FUnitTypeTable UnitTypes = FUnitTypeTable(NUM_HERO_TYPES);
    FHeroTypeTable HeroTypes = FHeroTypeTable(NUM_HERO_TYPES);
    const FSpellTable Spells;
    FIdGenerator Ids;
    const std::unique_ptr<IWizards> Wizards = CreateWizards(Spells, Ids);
    const FWizardId Merlin = Wizards->Add(FWizard());
    const FWizardId Freya = Wizards->Add(FWizard());
    FScriptedRandom Dices;
    std::unique_ptr<IHeroes> Heroes = CreateHeroes(UnitTypes, HeroTypes, *Wizards, Dices);
};

constexpr EUnitType Dwarf = EUnitType::HeroDwarf;

std::vector<uint8_t> Save(IHeroes & Heroes)
{
    FArchive Archive;
    Heroes.Serialize(Archive);
    EXPECT_FALSE(Archive.HasError());
    return Archive.GetData();
}

bool Load(const std::vector<uint8_t> & Data, IHeroes & Heroes)
{
    FArchive Archive(Data);
    Heroes.Serialize(Archive);
    return !Archive.HasError();
}

// A save as Serialize() writes it, with the same hero 35 times for each of these wizards
std::vector<uint8_t> SaveUnchecked(const std::vector<FWizardId> & Owners, const FHero & Hero)
{
    FArchive Archive;
    Archive.Block("Heroes", 1, [&]
    {
        uint32_t Count = static_cast<uint32_t>(Owners.size());
        Archive << Count;
        for(FWizardId Owner : Owners)
        {
            std::vector<FHero> All(NUM_HERO_TYPES, Hero);
            Archive << Owner;
            for(FHero & One : All)
            {
                Archive << One;
            }
        }
    });
    return Archive.GetData();
}

} // namespace


TEST_F(FHeroesTest, RollCopiesWhatTheTypeHas)
{
    HeroType(Dwarf).Abilities = HSA_MIGHT | HSA_FEMALE;
    HeroType(Dwarf).CastingSkill = 3;
    HeroType(Dwarf).Spells = {ESpell::Web, ESpell::Bless, ESpell::None, ESpell::None};
    HeroType(Dwarf).Names = {"Brax", "Gunther"};
    Heroes->Roll();

    const FHero Hero = Heroes->Get(Merlin, Dwarf);
    EXPECT_EQ(Hero.State, EHeroState::Free);
    EXPECT_EQ(Hero.Level, 0);
    EXPECT_EQ(Hero.Abilities, static_cast<uint32_t>(HSA_MIGHT | HSA_FEMALE));
    EXPECT_EQ(Hero.CastingSkill, 3);
    EXPECT_EQ(Hero.Spells, HeroType(Dwarf).Spells);
    EXPECT_EQ(Hero.Name, "Brax");
    EXPECT_EQ(Heroes->Get(Freya, Dwarf).Name, "Gunther");
    EXPECT_EQ(Dices.GetAsked().size(), 0u);
}


TEST_F(FHeroesTest, RollUsesTheNumbersOfFiveWizards)
{
    HeroType(Dwarf).PickCount = 1;
    Dices.Expect({Leadership, Might, Noble, Sage, Charmed});
    Heroes->Roll();
    EXPECT_TRUE(Dices.IsUsedUp());
    EXPECT_EQ(Heroes->Get(Merlin, Dwarf).Abilities, static_cast<uint32_t>(HSA_LEADERSHIP));
    EXPECT_EQ(Heroes->Get(Freya, Dwarf).Abilities, static_cast<uint32_t>(HSA_MIGHT));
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


TEST_F(FHeroesTest, SetChangesOneHero)
{
    Heroes->Roll();
    FHero Hero;
    Hero.State = EHeroState::Dead;
    Hero.Level = 4;
    Hero.Name = "Brax";
    Hero.Experience = 120;
    Heroes->Set(Freya, Dwarf, Hero);
    EXPECT_EQ(Heroes->Get(Freya, Dwarf), Hero);
    EXPECT_EQ(Heroes->Get(Merlin, Dwarf), FHero());
    EXPECT_EQ(Heroes->Get(Freya, EUnitType::HeroChosen), FHero());
}


TEST_F(FHeroesTest, TheDeadAreInTheOrderOfTheirTypes)
{
    Heroes->Roll();
    EXPECT_TRUE(Heroes->GetDead(Merlin).empty());
    SetState(EUnitType::HeroNecromancer, EHeroState::Dead, Merlin);
    SetState(Dwarf, EHeroState::Dead, Merlin);
    SetState(EUnitType::HeroKnight, EHeroState::Gone, Merlin);
    SetState(EUnitType::HeroPaladin, EHeroState::Dead, Freya);
    // Never comes back
    SetState(EUnitType::HeroChosen, EHeroState::Dead, Merlin);
    EXPECT_EQ(Heroes->GetDead(Merlin), (std::vector<EUnitType>{Dwarf, EUnitType::HeroNecromancer}));
}


TEST_F(FHeroesTest, PickRandomRollsWithinTheClass)
{
    Heroes->Roll();
    const auto AsType = [](int Index) { return std::optional(static_cast<EUnitType>(Index)); };
    EXPECT_EQ(Pick(EClass::Any, true, 0, {34}), AsType(33));
    EXPECT_EQ(Dices.GetAsked(), std::vector<int>{34});
    EXPECT_EQ(Pick(EClass::Hero, true, 0, {24}), AsType(23));
    EXPECT_EQ(Dices.GetAsked(), std::vector<int>{24});
    EXPECT_EQ(Pick(EClass::Champion, true, 0, {1}), AsType(24));
    EXPECT_EQ(Pick(EClass::Champion, true, 0, {10}), AsType(33));
    EXPECT_EQ(Dices.GetAsked(), std::vector<int>{10});
}


TEST_F(FHeroesTest, PickRandomTakesOnlyFreeHeroes)
{
    Heroes->Roll();
    SetState(static_cast<EUnitType>(3), EHeroState::Gone, Merlin);
    SetState(static_cast<EUnitType>(4), EHeroState::Dead, Merlin);
    SetState(static_cast<EUnitType>(5), EHeroState::Gone, Freya);
    EXPECT_EQ(Pick(EClass::Hero, false, 0, {4, 5, 6}), std::optional(static_cast<EUnitType>(5)));
}


TEST_F(FHeroesTest, FameDecidesUnlessTheHeroIsFree)
{
    Heroes->Roll();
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
    Heroes->Roll();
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
    Heroes->Roll();
    SetState(EUnitType::HeroKnight, EHeroState::Gone, Merlin);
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
    EXPECT_EQ(GetItemSlots(ht_Warrior), (FSlots{ist_Sword_Slot, ist_Armor_Slot, ist_Misc_Slot}));
    EXPECT_EQ(GetItemSlots(ht_Archer), (FSlots{ist_Bow_Slot, ist_Armor_Slot, ist_Misc_Slot}));
    EXPECT_EQ(GetItemSlots(ht_Battlecaster), (FSlots{ist_SwordStaff_Slot, ist_Armor_Slot, ist_Misc_Slot}));
    EXPECT_EQ(GetItemSlots(ht_Mage), (FSlots{ist_Staff_Slot, ist_Misc_Slot, ist_Misc_Slot}));
}


TEST_F(FHeroesTest, LoadsWhatWasSaved)
{
    Heroes->Roll();
    const FHero Hero = {EHeroState::Dead, 5, HSA_AGILITY | HSA_MIGHT, 7, {ESpell::Web, ESpell::DemonLord, ESpell::None, ESpell::Bless}, "Brax", 321};
    Heroes->Set(Freya, EUnitType::HeroChosen, Hero);
    const std::vector<uint8_t> Data = Save(*Heroes);

    const std::unique_ptr<IHeroes> Loaded = CreateHeroes(UnitTypes, HeroTypes, *Wizards, Dices);
    ASSERT_TRUE(Load(Data, *Loaded));
    EXPECT_EQ(Loaded->Get(Freya, EUnitType::HeroChosen), Hero);
    EXPECT_EQ(Loaded->Get(Merlin, EUnitType::HeroChosen), FHero());
    EXPECT_EQ(Save(*Loaded), Data);
}


TEST_F(FHeroesTest, RefusesDamagedSaves)
{
    Heroes->Roll();
    const std::vector<uint8_t> Good = Save(*Heroes);
    for(size_t Size = 0; Size < Good.size(); Size += 7)
    {
        EXPECT_FALSE(Load(std::vector<uint8_t>(Good.begin(), Good.begin() + static_cast<std::ptrdiff_t>(Size)), *Heroes)) << Size;
    }
    for(size_t Position = 0; Position < Good.size(); Position += 7)
    {
        std::vector<uint8_t> Damaged = Good;
        Damaged[Position] = static_cast<uint8_t>(Damaged[Position] ^ 0x81);
        EXPECT_FALSE(Load(Damaged, *Heroes)) << Position;
    }
}


TEST_F(FHeroesTest, RefusesImpossibleValues)
{
    FHero Hero;
    EXPECT_TRUE(Load(SaveUnchecked({Merlin, Freya}, Hero), *Heroes));
    EXPECT_FALSE(Load(SaveUnchecked({Merlin, Merlin}, Hero), *Heroes));
    EXPECT_FALSE(Load(SaveUnchecked({FWizardId()}, Hero), *Heroes));

    for(const auto & [Level, bIsPossible] : std::vector<std::pair<int, bool>>{{-1, false}, {0, true}, {8, true}, {9, false}})
    {
        Hero.Level = Level;
        EXPECT_EQ(Load(SaveUnchecked({Merlin}, Hero), *Heroes), bIsPossible) << Level;
    }
    Hero.Level = 0;
    Hero.State = EHeroState::Count;
    EXPECT_FALSE(Load(SaveUnchecked({Merlin}, Hero), *Heroes));
}
