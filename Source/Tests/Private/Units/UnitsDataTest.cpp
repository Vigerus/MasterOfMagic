#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "Units/UnitsFixture.h"

namespace
{

std::vector<uint8_t> Save(IUnits & Units)
{
    FArchive Archive;
    Units.Serialize(Archive);
    EXPECT_FALSE(Archive.HasError());
    return Archive.GetData();
}


bool Load(const std::vector<uint8_t> & Data, IUnits & Units)
{
    FArchive Archive(Data);
    Units.Serialize(Archive);
    return !Archive.HasError();
}

} // namespace


TEST_F(FUnitsTest, ANewUnitHasDoneItsTurn)
{
    const FUnitId Id = Add(Soldier, BelowHome, Merlin);

    FUnit Expected;
    Expected.Id = Id;
    Expected.Owner = Merlin;
    Expected.Type = Soldier;
    Expected.Position = BelowHome;
    Expected.Moves = 2;
    Expected.Sight = 1;
    Expected.bIsFinished = true;
    EXPECT_EQ(Get(Id), Expected);
}


// For a battle, which has its own place for it
TEST_F(FUnitsTest, AUnitCanBeMadeWithoutAddingIt)
{
    FNewUnit NewUnit = FromTown(Soldier, Merlin, wq_Mithril);
    NewUnit.Experience = 60;
    NewUnit.Limit = 0;
    AddSoldier(Merlin);
    AddSoldier(Merlin);
    Random.Rolls = {2};
    const FUnit Made = Units->Make(NewUnit, With(Merlin, EOverlandEnchantment::ChaosSurge));

    FUnit Expected;
    Expected.Owner = Merlin;
    Expected.Type = Soldier;
    Expected.Position = Home;
    Expected.Moves = 2;
    Expected.Sight = 1;
    Expected.bIsFinished = true;
    Expected.Level = 2;
    Expected.Experience = 60;
    Expected.Weapons = wq_Mithril;
    Expected.Mutations = CC_ARMOR;
    EXPECT_EQ(Made, Expected);
    EXPECT_EQ(Units->GetAll().size(), 2U);
}


TEST_F(FUnitsTest, IdsAreNeverUsedAgain)
{
    const FUnitId First = Add(Soldier);
    const FUnitId Second = Add(Soldier);
    const FUnitId Third = Add(Soldier);
    Units->Remove(Third, EUnitLoss::Killed);
    Units->Remove(First, EUnitLoss::Killed);
    EXPECT_EQ(Units->Find(First), nullptr);
    EXPECT_EQ(Units->Find(FUnitId()), nullptr);

    const FUnitId Fourth = Add(Soldier);
    EXPECT_GT(Fourth, Third);
    EXPECT_EQ(Units->GetAll(), (std::vector<FUnitId>{Second, Fourth}));

    // Also after taking over units from elsewhere
    FUnit Old;
    Old.Id = FUnitId(500);
    Units = Make({Old});
    EXPECT_EQ(Add(Soldier), FUnitId(501));
}


TEST_F(FUnitsTest, ThereIsALimitForUnits)
{
    FNewUnit NewUnit;
    NewUnit.Limit = 2;
    for(int Index = 0; Index < 3; Index++)
    {
        EXPECT_TRUE(Units->Create(NewUnit, None).has_value());
    }
    EXPECT_FALSE(Units->Create(NewUnit, None).has_value());

    NewUnit.Limit = 5000;
    while(Units->GetAll().size() < 1000)
    {
        ASSERT_TRUE(Units->Create(NewUnit, None).has_value());
    }
    EXPECT_EQ(Units->GetCount(), 1000);
    EXPECT_FALSE(Units->Create(NewUnit, None).has_value());
    AddCandidate(Merlin, FHero{.Type = Bard});
    EXPECT_FALSE(Units->Hire(Merlin, Bard, Home).has_value());
    EXPECT_TRUE(Has(Units->GetHeroes(Merlin).GetCandidates(), Bard));
}


TEST_F(FUnitsTest, AlchemyIsOnlyForTownsWithoutBetterWeapons)
{
    Wizards->AddRetort(Merlin, ERetort::Alchemy);
    const auto GetWeapons = [&](const FNewUnit & NewUnit) { return Get(*Units->Create(NewUnit, None)).Weapons; };
    EXPECT_EQ(GetWeapons(FromTown(Soldier, Merlin, wq_Normal)), wq_Magic);
    EXPECT_EQ(GetWeapons(FromTown(Soldier, Merlin, wq_Mithril)), wq_Mithril);
    EXPECT_EQ(GetWeapons(WithExperience(Soldier, Merlin, 0)), wq_Normal);
    EXPECT_EQ(GetWeapons(FromTown(Soldier, Raven, wq_Normal)), wq_Normal);
}


TEST_F(FUnitsTest, ChaosSurgeChangesNewUnitsFromTowns)
{
    const FOverlandEnchantmentSet Surge = With(Merlin, EOverlandEnchantment::ChaosSurge);
    Random.Rolls = {3};
    EXPECT_EQ(Get(*Units->Create(FromTown(Soldier, Merlin), Surge)).Mutations, CC_BREATH);

    // No more rolls for these
    EXPECT_EQ(Get(*Units->Create(WithExperience(Soldier, Merlin, 0), Surge)).Mutations, 0);
    EXPECT_EQ(Get(*Units->Create(FromTown(Soldier, Raven), Surge)).Mutations, 0);
    EXPECT_EQ(Get(*Units->Create(FromTown(Monster, Merlin), Surge)).Mutations, 0);
    EXPECT_EQ(Random.AskedSides, std::vector<int>{3});
}


TEST_F(FUnitsTest, ChaosChannelsRollsAgainForWhatDoesNotFit)
{
    const auto Roll = [&](EUnitType Type, const std::vector<int> & Rolls)
    {
        Random.Rolls = Rolls;
        Random.AskedSides.clear();
        const FUnitId Id = Add(Type);
        Units->ApplyChaosChannels(Id);
        EXPECT_EQ(Random.AskedSides, std::vector<int>(Rolls.size(), 3));
        return Get(Id).Mutations;
    };
    Info(EUnitType::WarBears).MoveFlags = MV_FLYING;
    EXPECT_EQ(Roll(Soldier, {1}), CC_FLIGHT);
    EXPECT_EQ(Roll(Soldier, {2}), CC_ARMOR);
    EXPECT_EQ(Roll(Soldier, {3}), CC_BREATH);
    EXPECT_EQ(Roll(Ship, {1, 2, 1, 3}), CC_BREATH);
    EXPECT_EQ(Roll(EUnitType::WarBears, {1, 2, 3}), CC_BREATH);
    EXPECT_EQ(Roll(Shaman, {2, 1}), CC_FLIGHT);

    // What it has already stays, also for a unit that is not in the module.
    FUnit Summoned;
    Summoned.Type = Soldier;
    Summoned.Weapons = wq_Mithril;
    Summoned.Mutations = UM_UNDEAD;
    Random.Rolls = {2};
    Random.AskedSides.clear();
    Units->ApplyChaosChannels(Summoned);
    EXPECT_EQ(Summoned.Mutations, UM_UNDEAD | CC_ARMOR);
    EXPECT_EQ(Summoned.Weapons, wq_Mithril);
}


TEST_F(FUnitsTest, TheLevelOfANewUnit)
{
    Wizards->AddRetort(Merlin, ERetort::Warlord);
    const FOverlandEnchantmentSet Crusade = With(Merlin, EOverlandEnchantment::Crusade);
    const auto GetLevel = [&](const FNewUnit & NewUnit) { return Get(*Units->Create(NewUnit, Crusade)).Level; };

    EXPECT_EQ(GetLevel(WithExperience(Soldier, Merlin, 0)), 0);     // no bonus without experience
    EXPECT_EQ(GetLevel(FromTown(Soldier, Merlin)), 2);
    EXPECT_EQ(GetLevel(WithExperience(Soldier, Merlin, 20)), 3);
    EXPECT_EQ(GetLevel(WithExperience(Soldier, Raven, 60)), 2);
    EXPECT_EQ(GetLevel(WithExperience(Monster, Merlin, 60)), 0);

    FNewUnit NewMercenary = WithExperience(Soldier, Merlin, 0);
    NewMercenary.Level = 2;
    const FUnit Mercenary = Get(*Units->Create(NewMercenary, Crusade));
    EXPECT_EQ(Mercenary.Level, 2);
    EXPECT_EQ(Mercenary.Experience, 60);
}


TEST_F(FUnitsTest, LevelsNeedExperience)
{
    const std::vector<std::vector<int>> SoldierLevels = {{0, 0}, {19, 0}, {20, 1}, {59, 1}, {60, 2}, {119, 2}, {120, 3}, {5000, 3}};
    for(const std::vector<int> & Step : SoldierLevels)
    {
        const FUnitId Id = AddSoldier(Merlin);
        Teach(Id, Step[0], None);
        EXPECT_EQ(Get(Id).Level, Step[1]) << Step[0];
        EXPECT_EQ(Get(Id).Experience, std::min(Step[0], 120));
    }

    const FUnitId Hero = AddHero(Merlin);
    const std::vector<std::vector<int>> HeroLevels = {{119, 2}, {199, 3}, {200, 4}, {300, 5}, {450, 6}, {600, 7}, {999, 7}, {1000, 8}, {5000, 8}};
    for(const std::vector<int> & Step : HeroLevels)
    {
        Teach(Hero, Step[0] - Get(Hero).Experience, None);
        EXPECT_EQ(Get(Hero).Level, Step[1]) << Step[0];
        EXPECT_EQ(Get(Hero).Experience, std::min(Step[0], 1000));
    }
}


// After a battle the level comes with the next turn, as in the original.
TEST_F(FUnitsTest, ExperienceAloneDoesNotChangeTheLevel)
{
    const FUnitId Id = AddSoldier(Merlin);
    Units->AddExperience(Id, 25);
    EXPECT_EQ(Get(Id).Experience, 25);
    EXPECT_EQ(Get(Id).Level, 0);
    Units->UpdateLevel(Id, None);
    EXPECT_EQ(Get(Id).Level, 1);
}


TEST_F(FUnitsTest, FantasticCreaturesKeepTheLevelTheyHave)
{
    FUnit Creature = Get(Add(EUnitType::MagicSpirit, Home, Merlin));
    Creature.Level = 2;
    Creature.Experience = 5000;
    Creature.Enchantments = UE_HEROISM;
    const FUnit Before = Creature;
    Units->UpdateLevel(Creature, With(Merlin, EOverlandEnchantment::Crusade));
    EXPECT_EQ(Creature, Before);
}


// One that only lives in a battle
TEST_F(FUnitsTest, UpdatesTheLevelOfAUnitThatIsNotThere)
{
    FUnit Summoned;
    Summoned.Type = Soldier;
    Summoned.Owner = Merlin;
    Summoned.Experience = 500;
    Summoned.Enchantments = UE_HEROISM | UE_BLESS;
    Units->UpdateLevel(Summoned, With(Merlin, EOverlandEnchantment::Crusade));
    EXPECT_EQ(Summoned.Level, UL_ELITE + 1);
    EXPECT_EQ(Summoned.Experience, 120);
    EXPECT_EQ(Summoned.Enchantments, static_cast<uint32_t>(UE_BLESS));
    EXPECT_TRUE(Units->GetAll().empty());
}


TEST_F(FUnitsTest, TheBaseLevelHasNoBonuses)
{
    Wizards->AddRetort(Merlin, ERetort::Warlord);
    FUnit Lost;
    Lost.Type = Soldier;
    Lost.Owner = Merlin;
    Lost.Enchantments = UE_HEROISM;
    Lost.Level = 5;
    Lost.Experience = 70;
    Units->UpdateBaseLevel(Lost);
    EXPECT_EQ(Lost.Level, 2);
    EXPECT_EQ(Lost.Experience, 70);
    EXPECT_EQ(Lost.Enchantments, static_cast<uint32_t>(UE_HEROISM));

    Lost.Experience = 5000;
    Units->UpdateBaseLevel(Lost);
    EXPECT_EQ(Lost.Level, UL_ELITE);
    EXPECT_EQ(Lost.Experience, 120);

    Lost.Type = Bard;
    Lost.Hero = FHeroGear();
    Lost.Experience = 5000;
    Units->UpdateBaseLevel(Lost);
    EXPECT_EQ(Lost.Level, UNIT_LEVEL_MAX);
    EXPECT_EQ(Lost.Experience, 1000);

    // It learns nothing and keeps its level, but not more than the highest one.
    FUnit Creature;
    Creature.Type = EUnitType::MagicSpirit;
    Creature.Level = 9;
    Creature.Experience = 5000;
    Units->UpdateBaseLevel(Creature);
    EXPECT_EQ(Creature.Level, UNIT_LEVEL_MAX);
    EXPECT_EQ(Creature.Experience, 5000);
}


// In the original a hero is still a candidate while he offers himself.
TEST_F(FUnitsTest, ACandidateCanBeLost)
{
    const FUnitId Id = AddHero(Merlin);
    AddCandidate(Merlin, FHero{.Type = Bard});
    Units->Remove(Id, EUnitLoss::Destroyed);
    EXPECT_EQ(Units->GetHeroes(Merlin).Find(Bard), nullptr);
}


TEST_F(FUnitsTest, TheOldCodeCanReplaceUnits)
{
    const FUnitId Id = AddSoldier(Merlin);
    Units->SetOwner(Id, Raven);
    Units->SetMoveFailed(Id, true);
    Units->SetDrawPriority(Id, 3);
    FUnit Changed = Get(Id);
    EXPECT_EQ(Changed.Owner, Raven);
    EXPECT_TRUE(Changed.bMoveFailed);
    EXPECT_EQ(Changed.DrawPriority, 3);

    Changed.Level = 4;
    Changed.Damage = 7;
    Units->Overwrite(Changed);
    EXPECT_EQ(Get(Id), Changed);

    Changed.Id = FUnitId(9000);
    Units->TakeOver({Changed});
    EXPECT_EQ(Units->GetAll(), std::vector{FUnitId(9000)});
    EXPECT_GT(AddSoldier(Merlin).GetValue(), 9000u);        // never an ID that was used before
}


TEST_F(FUnitsTest, UnitsAreFoundInAnyOrderOfTheirIds)
{
    const FUnit Example = Get(AddSoldier(Merlin));
    std::vector<FUnit> Shuffled;
    for(const uint32_t Id : {70u, 20u, 90u, 30u, 10u, 80u, 40u})
    {
        Shuffled.push_back(Example);
        Shuffled.back().Id = FUnitId(Id);
        Shuffled.back().Damage = static_cast<int>(Id);
    }
    Units->TakeOver(Shuffled);
    for(const FUnit & Unit : Shuffled)
    {
        ASSERT_NE(Units->Find(Unit.Id), nullptr) << Unit.Id.GetValue();
        EXPECT_EQ(*Units->Find(Unit.Id), Unit);
    }
    for(const uint32_t Missing : {0u, 5u, 25u, 100u})
    {
        EXPECT_EQ(Units->Find(FUnitId(Missing)), nullptr) << Missing;
    }
    Units->Remove(FUnitId(30), EUnitLoss::Killed);
    EXPECT_EQ(Units->Find(FUnitId(30)), nullptr);
    EXPECT_EQ(Get(FUnitId(10)).Damage, 10);
    EXPECT_EQ(Units->GetAll().size(), Shuffled.size() - 1);
}


TEST_F(FUnitsTest, HeroismEndsWhenTheUnitIsElite)
{
    const FUnitId Id = AddSoldier(Merlin);
    Units->SetEnchantments(Id, UE_HEROISM | UE_BLESS);
    Teach(Id, 119, None);
    EXPECT_EQ(Get(Id).Level, UL_ELITE);
    EXPECT_EQ(Get(Id).Enchantments, UE_HEROISM | UE_BLESS);
    Teach(Id, 1, None);
    EXPECT_EQ(Get(Id).Level, UL_ELITE);
    EXPECT_EQ(Get(Id).Enchantments, static_cast<uint32_t>(UE_BLESS));
}


TEST_F(FUnitsTest, WarlordAndCrusadeRaiseTheLevelUpToEight)
{
    Wizards->AddRetort(Merlin, ERetort::Warlord);
    const FOverlandEnchantmentSet Crusade = With(Merlin, EOverlandEnchantment::Crusade);

    const FUnitId Id = AddSoldier(Merlin);
    Teach(Id, 120, None);
    EXPECT_EQ(Get(Id).Level, 4);
    Teach(Id, 0, Crusade);
    EXPECT_EQ(Get(Id).Level, 5);
    Units->SetMutations(Id, UM_UNDEAD);
    Teach(Id, 0, Crusade);
    EXPECT_EQ(Get(Id).Level, 4);

    const FUnitId Hero = AddHero(Merlin);
    Teach(Hero, 1000, Crusade);
    EXPECT_EQ(Get(Hero).Level, 8);

    const FUnitId Other = AddSoldier(Raven);
    Teach(Other, 20, Crusade);
    EXPECT_EQ(Get(Other).Level, 1);
}


TEST_F(FUnitsTest, FindsUnitsOnASquare)
{
    const FUnitId First = Add(Soldier, Home, Merlin);
    const FUnitId Second = Add(Soldier, BelowHome, Merlin);
    Add(Soldier, Elsewhere, Merlin);
    const FUnitId InTower = Add(Soldier, Home, Merlin);
    const FUnitId Neutral = Add(Soldier, Home);
    Units->SetPosition(InTower, Home, true);

    EXPECT_EQ(Units->GetAt(Home), (std::vector<FUnitId>{First, InTower, Neutral}));
    EXPECT_EQ(Units->GetAt(BelowHome), (std::vector<FUnitId>{Second, InTower}));
    EXPECT_EQ(Units->CountAt(Home, Merlin), 2);
    EXPECT_EQ(Units->CountAt(BelowHome, Merlin), 2);
    EXPECT_EQ(Units->CountAt(Home, Raven), 0);
    EXPECT_EQ(Units->CountAt(Home, FWizardId()), 1);

    // More than fit on a square
    for(int Index = 0; Index < 12; Index++)
    {
        Add(Soldier, Elsewhere, Raven);
    }
    EXPECT_EQ(Units->GetAt(Elsewhere).size(), 13u);
    EXPECT_EQ(Units->CountAt(Elsewhere, Raven), 12);
}


TEST_F(FUnitsTest, SettersChangeOnlyTheirUnit)
{
    const FUnitId Id = AddSoldier(Merlin);
    const FUnitId Other = AddSoldier(Merlin);
    const FUnit OtherBefore = Get(Other);
    FUnit Expected = Get(Id);

    Units->SetPosition(Id, BelowHome, true);
    Units->SetOrder(Id, EUnitOrder::GoTo, {3, 4});
    Units->SetMovesLeft(Id, 1);
    Units->SetFinished(Id, false);
    Units->SetRoad(Id, 7, {5, 6});
    Units->SetDamage(Id, 2);
    Units->SetEnchantments(Id, UE_BLESS);
    Units->SetMutations(Id, UM_UNDEAD);

    Expected.Position = BelowHome;
    Expected.bIsInTower = true;
    Expected.Order = EUnitOrder::GoTo;
    Expected.Destination = {3, 4};
    Expected.MovesLeft = 1;
    Expected.bIsFinished = false;
    Expected.RoadTurnsLeft = 7;
    Expected.RoadStart = {5, 6};
    Expected.Damage = 2;
    Expected.Enchantments = UE_BLESS;
    Expected.Mutations = UM_UNDEAD;
    EXPECT_EQ(Get(Id), Expected);
    EXPECT_EQ(Get(Other), OtherBefore);

    Units->SetDamage(Id, 130);
    EXPECT_EQ(Get(Id).Damage, -126);
}


TEST_F(FUnitsTest, HeroesTakeTheFirstFreeSlot)
{
    const std::vector<EUnitType> Types = {Bard, Sage, EUnitType::HeroDwarf, EUnitType::HeroThief, EUnitType::HeroDruid, EUnitType::HeroNinja};
    std::vector<FUnitId> Hired;
    for(const EUnitType Type : Types)
    {
        EXPECT_TRUE(Units->HasFreeHeroSlot(Merlin));
        EXPECT_EQ(Units->FindFreeHeroSlot(Merlin), static_cast<int>(Hired.size()));
        Hired.push_back(AddHero(Merlin, Type));
        EXPECT_EQ(Get(Hired.back()).Hero->Slot, static_cast<int>(Hired.size()) - 1);
    }
    EXPECT_FALSE(Units->HasFreeHeroSlot(Merlin));
    EXPECT_FALSE(Units->FindFreeHeroSlot(Merlin).has_value());
    EXPECT_TRUE(Units->HasFreeHeroSlot(Raven));
    AddCandidate(Merlin, FHero{.Type = EUnitType::HeroRogue});
    EXPECT_FALSE(Units->Hire(Merlin, EUnitType::HeroRogue, Home).has_value());
    EXPECT_TRUE(Has(Units->GetHeroes(Merlin).GetCandidates(), EUnitType::HeroRogue));
    EXPECT_EQ(Units->GetAll().size(), 6u);

    Units->Remove(Hired[2], EUnitLoss::Killed);
    EXPECT_EQ(Get(AddHero(Merlin, EUnitType::HeroRogue)).Hero->Slot, 2);
}


TEST_F(FUnitsTest, AHiredHeroCanMoveAtOnce)
{
    Wizards->AddRetort(Merlin, ERetort::Warlord);
    const FUnit Hero = Get(AddHero(Merlin, Bard, 0, 3));
    EXPECT_EQ(Hero.Hero, (FHeroGear{0, "Serena", {}}));
    EXPECT_EQ(Hero.Position, Home);
    EXPECT_FALSE(Hero.bIsFinished);
    EXPECT_EQ(Hero.MovesLeft, 4);
    EXPECT_EQ(Hero.Level, 3);       // without Warlord until the next turn
    EXPECT_EQ(Hero.Experience, 120);
    ASSERT_EQ(Units->GetHeroes(Merlin).GetHeroes().size(), 1u);
    EXPECT_EQ(Units->GetHeroes(Merlin).GetHeroes()[0].Unit, Hero.Id);

    const FUnit Best = Get(AddHero(Raven, Bard, 0, 8));
    EXPECT_EQ(Best.Level, 6);
    EXPECT_EQ(Best.Experience, 450);
}


TEST_F(FUnitsTest, ResurrectionBringsBackTheExperience)
{
    Wizards->AddRetort(Merlin, ERetort::Warlord);
    FHero Dead;
    Dead.Type = Bard;
    Dead.Name = "Serena";
    Dead.Level = 2;
    Dead.Experience = 250;
    Units->SetHeroes(Merlin, FHeroRoster({}, {}, {Dead}));

    const std::optional<FUnitId> Id = Units->Resurrect(Merlin, Bard, BelowHome, With(Merlin, EOverlandEnchantment::Crusade));
    ASSERT_TRUE(Id.has_value());
    const FUnit Hero = Get(*Id);
    EXPECT_EQ(Hero.Position, BelowHome);
    EXPECT_EQ(Hero.Experience, 250);
    EXPECT_EQ(Hero.Level, 6);
    EXPECT_EQ(Hero.Hero->Name, "Serena");
    EXPECT_FALSE(Hero.bIsFinished);
    EXPECT_EQ(Hero.MovesLeft, 4);
    EXPECT_TRUE(Has(Units->GetHeroes(Merlin).GetHeroes(), Bard));
}


TEST_F(FUnitsTest, APrisonerIsAHeroForFree)
{
    AddCandidate(Merlin, FHero{.Type = Bard});
    Random.Rolls = {1, ToIndex(Bard) + 1};
    EXPECT_EQ(Units->PickPrisoner(Merlin), Bard);
    Units->AddPrisoner(Merlin, Bard, Elsewhere);
    ASSERT_EQ(Units->GetAt(Elsewhere).size(), 1u);
    EXPECT_TRUE(Get(Units->GetAt(Elsewhere)[0]).Hero.has_value());
}


TEST_F(FUnitsTest, HeroesHaveNamesAndItems)
{
    const FUnitId Hero = AddHero(Merlin);
    Units->SetHeroName(Hero, "Torin");
    Units->SetHeroItem(Hero, 2, FItemId(9));
    EXPECT_EQ(Get(Hero).Hero, (FHeroGear{0, "Torin", {FItemId(), FItemId(), FItemId(9)}}));
    Units->SetHeroItem(Hero, 2, FItemId());
    EXPECT_EQ(Get(Hero).Hero, (FHeroGear{0, "Torin", {}}));
}


TEST_F(FUnitsTest, WhatHappensToALostHero)
{
    struct FCase
    {
        EUnitType Type;
        EUnitLoss Loss;
        bool bComesBack;
        bool bLosesItem;
    };
    const std::vector<FCase> Cases =
    {
        {Bard, EUnitLoss::Killed, true, false},
        {Bard, EUnitLoss::Dismissed, true, true},
        {Bard, EUnitLoss::Destroyed, false, false},
        {EUnitType::HeroChosen, EUnitLoss::Killed, true, true},
        {EUnitType::HeroChosen, EUnitLoss::Dismissed, true, true},
        {EUnitType::HeroChosen, EUnitLoss::Destroyed, true, true}
    };
    Wizards->AddRetort(Merlin, ERetort::Warlord);
    for(const FCase & Case : Cases)
    {
        const FUnitId Id = AddHero(Merlin, Case.Type, HSA_LUCKY);
        const FItemId Item = GiveItem(Id, 0, 0, 1);
        Units->SetHeroName(Id, "Torin");
        Teach(Id, 130, None);
        EXPECT_EQ(Get(Id).Level, 4);
        Items.Removed.clear();
        Units->Remove(Id, Case.Loss);

        EXPECT_EQ(Units->Find(Id), nullptr);
        const FHero * Hero = Units->GetHeroes(Merlin).Find(Case.Type);
        ASSERT_EQ(Hero != nullptr, Case.bComesBack);
        if(Hero != nullptr)
        {
            EXPECT_TRUE(Has(Units->GetHeroes(Merlin).GetCandidates(), Case.Type));
            EXPECT_EQ(Hero->Level, 3);     // without Warlord
            EXPECT_EQ(Hero->Experience, 130);
            EXPECT_EQ(Hero->Name, "Torin");
            EXPECT_EQ(Hero->Abilities, static_cast<uint32_t>(HSA_LUCKY));
            EXPECT_FALSE(Hero->Unit.IsValid());
        }
        EXPECT_EQ(Items.Removed, Case.bLosesItem ? std::vector<FItemId>{Item} : std::vector<FItemId>());
    }
}


TEST_F(FUnitsTest, LoadsWhatWasSaved)
{
    const FUnitId Hero = AddHero(Merlin);
    GiveItem(Hero, IP_FLIGHT);
    AddHero(Merlin, Sage);
    AddHero(Raven);
    const FUnitId Id = Add(Ship, BelowHome);
    Units->SetPosition(Id, BelowHome, true);
    Units->SetOrder(Id, EUnitOrder::PurifyDone, {59, 39});
    Units->SetRoad(Id, 3, {1, 2});
    Units->SetDamage(Id, 5);
    Units->SetEnchantments(Id, UE_INVULNERABILITY);
    Units->SetMutations(Id, C_STASISLINGER);
    Units->SetUpkeepPercent(Raven, 50);
    const FUnitId Soldiers = AddSoldier(Raven);
    ASSERT_EQ(Units->GetGoldUpkeep(Soldiers), 1);

    const std::vector<uint8_t> Data = Save(*Units);
    const std::unique_ptr<IUnits> Loaded = Make();
    Loaded->Create(FNewUnit(), None);
    ASSERT_TRUE(Load(Data, *Loaded));
    ASSERT_EQ(Loaded->GetAll(), Units->GetAll());
    for(const FUnitId Unit : Units->GetAll())
    {
        EXPECT_EQ(*Loaded->Find(Unit), Get(Unit));
    }
    EXPECT_EQ(Loaded->GetGoldUpkeep(Soldiers), 1);
    EXPECT_EQ(Save(*Loaded), Data);
}


TEST_F(FUnitsTest, RefusesDamagedSaves)
{
    AddHero(Merlin);
    AddSoldier(Raven);
    const std::vector<uint8_t> Good = Save(*Units);
    const std::unique_ptr<IUnits> Loaded = Make();
    for(size_t Size = 0; Size < Good.size(); Size++)
    {
        EXPECT_FALSE(Load(std::vector<uint8_t>(Good.begin(), Good.begin() + static_cast<std::ptrdiff_t>(Size)), *Loaded)) << Size;
    }
    for(size_t Position = 0; Position < Good.size(); Position++)
    {
        std::vector<uint8_t> Damaged = Good;
        Damaged[Position] = static_cast<uint8_t>(Damaged[Position] ^ 0x81);
        EXPECT_FALSE(Load(Damaged, *Loaded)) << Position;
    }
}


TEST_F(FUnitsTest, RefusesImpossibleValues)
{
    FUnit Soldiers;
    Soldiers.Id = FUnitId(1);
    Soldiers.Type = Soldier;
    FUnit Hero;
    Hero.Id = FUnitId(2);
    Hero.Owner = Merlin;
    Hero.Type = Bard;
    Hero.Hero = FHeroGear();
    FUnit SecondHero = Hero;
    SecondHero.Id = FUnitId(3);
    SecondHero.Hero->Slot = 1;

    const auto CanLoad = [&](const std::vector<FUnit> & All)
    {
        FArchive Archive;
        Make(All)->Serialize(Archive);
        return Load(Archive.GetData(), *Make());
    };
    ASSERT_TRUE(CanLoad({Soldiers, Hero, SecondHero}));

    const auto CanLoadWith = [&](auto Change)
    {
        std::vector<FUnit> All = {Soldiers, Hero, SecondHero};
        Change(All);
        return CanLoad(All);
    };
    EXPECT_FALSE(CanLoadWith([](std::vector<FUnit> & All) { All[0].Id = FUnitId(); }));
    EXPECT_FALSE(CanLoadWith([](std::vector<FUnit> & All) { All[0].Id = FUnitId(3); }));
    EXPECT_FALSE(CanLoadWith([](std::vector<FUnit> & All) { All[0].Weapons = 4; }));
    EXPECT_FALSE(CanLoadWith([](std::vector<FUnit> & All) { All[0].Weapons = -1; }));
    EXPECT_FALSE(CanLoadWith([](std::vector<FUnit> & All) { All[0].Mutations = 1; }));
    EXPECT_FALSE(CanLoadWith([](std::vector<FUnit> & All) { All[0].Position.Square.X = 60; }));
    EXPECT_FALSE(CanLoadWith([](std::vector<FUnit> & All) { All[0].Hero = FHeroGear{3, "", {}}; }));
    EXPECT_FALSE(CanLoadWith([](std::vector<FUnit> & All) { All[1].Owner = FWizardId(); }));
    EXPECT_FALSE(CanLoadWith([](std::vector<FUnit> & All) { All[1].Hero->Slot = 1; }));
    EXPECT_FALSE(CanLoadWith([](std::vector<FUnit> & All) { All[1].Hero->Slot = 6; }));
    EXPECT_FALSE(CanLoadWith([](std::vector<FUnit> & All) { All[1].Type = EUnitType::Count; }));

    const FUnitTypeTable AllTypes = UnitTypes;
    UnitTypes.resize(static_cast<size_t>(ToIndex(Soldier)));
    EXPECT_FALSE(CanLoad({Soldiers}));
    EXPECT_TRUE(CanLoad({Hero}));
    UnitTypes = AllTypes;
}
