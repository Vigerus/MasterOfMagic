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
#include "IItems.h"
#include "IWizards.h"

#include "Units/HeroesFakes.h"

using namespace HeroFakes;

namespace
{

constexpr int ItemTypeCount = 10;
constexpr size_t MaxItemCount = 132;
constexpr uint32_t AllTypes = (1u << ItemTypeCount) - 1;

// Indexes of powers, the first of each group
constexpr int Attack = 0;
constexpr int Defense = 6;
constexpr int ToHit = 12;
constexpr int Moves = 15;
constexpr int Resistance = 19;
constexpr int SpellSkill = 25;
constexpr int SpellSave = 29;
constexpr int Vampiric = 33;
constexpr int Flaming = 34;
constexpr int Endless = 35;             // with a very long name

// Powers with the kinds of the original, each costs 10 times its index
FItemTables MakeTables()
{
    FItemTables Tables;
    Tables.Powers.resize(NUM_ITEM_POWER_RECORDS);
    const std::vector<std::pair<int, int>> Kinds =
    {
        {Attack, ipt_Attack}, {Defense, ipt_Defense}, {ToHit, ipt_ToHit}, {Moves, ipt_Movement}, {Resistance, ipt_Resist},
        {SpellSkill, ipt_SpellSkill}, {SpellSave, ipt_SpellSave}, {Vampiric, ipt_Special}
    };
    for(int Power = 0; Power < NUM_ITEM_POWER_RECORDS; Power++)
    {
        FItemPowerInfo & Info = Tables.Powers[static_cast<size_t>(Power)];
        Info.ItemTypes = AllTypes;
        Info.Cost = Power * 10;
        for(const auto & [First, Kind] : Kinds)
        {
            Info.Kind = (Power >= First) ? Kind : Info.Kind;
        }
    }
    Tables.Powers[Vampiric].Name = "Vampiric";
    Tables.Powers[Vampiric].Powers = IP_VAMPIRIC;
    Tables.Powers[Flaming].Name = "Flaming";
    Tables.Powers[Flaming].Powers = IP_FLAMING;
    Tables.Powers[Endless].Name = "abcdefghijklmnopqrstuvwxyz";
    return Tables;
}

class FItemsTest : public testing::Test
{
protected:
    void AddPrefab(const std::string & Name, int Cost, bool bHasSpecialPowers = false, const std::array<int, NUM_MAGIC_TYPES> & Books = {})
    {
        FPrefabItem Prefab;
        Prefab.Item.Name = Name;
        Prefab.Item.Cost = Cost;
        Prefab.Books = Books;
        Prefab.bHasSpecialPowers = bHasSpecialPowers;
        Tables.Prefabs.push_back(Prefab);
    }

    FItem CreateRandom(int Power, int CostLimit, const std::vector<int> & Rolls)
    {
        Dice.Expect(Rolls);
        const FItemId Id = Items->CreateRandom(Power, Merlin, CostLimit);
        EXPECT_TRUE(Dice.IsUsedUp());
        const FItem * Item = Items->Find(Id);
        EXPECT_NE(Item, nullptr);
        return Item ? *Item : FItem();
    }

    // 50 prefabs that do not exist, and then these rolls
    static std::vector<int> WithoutPrefab(const std::vector<int> & Rolls)
    {
        std::vector<int> Result(50, 250);
        Result.insert(Result.end(), Rolls.begin(), Rolls.end());
        return Result;
    }

    FItem Calculate(int Type, const std::vector<int> & Powers, int Icon = 0) const { return Items->Calculate(FItemDesign{Type, Icon, Powers, ESpell::None, 0}); }

    void SetSpellCost(ESpell Spell, int Cost) { Spells[static_cast<size_t>(ToIndex(Spell))].CastingCost = Cost; }

    FItemTables Tables = MakeTables();
    FSpellTable Spells = FSpellTable(static_cast<size_t>(ToIndex(ESpell::Count)));
    FIdGenerator Ids;
    const std::unique_ptr<IWizards> Wizards = CreateWizards(Spells, Ids);
    const FWizardId Merlin = Wizards->Add(FWizard());
    const FWizardId Freya = Wizards->Add(FWizard());
    FScriptedRandom Dice;
    std::unique_ptr<IItems> Items = CreateItems(Tables, Spells, *Wizards, Dice, Ids);
};

std::vector<uint8_t> Save(IItems & Items)
{
    FArchive Archive;
    Items.Serialize(Archive);
    EXPECT_FALSE(Archive.HasError());
    return Archive.GetData();
}

bool Load(const std::vector<uint8_t> & Data, IItems & Items)
{
    FArchive Archive(Data);
    Items.Serialize(Archive);
    return !Archive.HasError();
}

FItem MakeItem(uint32_t Id, int Type = it_Sword)
{
    FItem Item;
    Item.Id = FItemId(Id);
    Item.Type = Type;
    Item.Cost = 100;
    return Item;
}

using FOldVault = std::pair<FWizardId, IItems::FVault>;

// A save as Serialize() writes it, but with things that the module would never do.
std::vector<uint8_t> SaveUnchecked(std::vector<FItem> Items, std::vector<FOldVault> Vaults)
{
    FArchive Archive;
    Archive.Block("Items", 1, [&]
    {
        Archive << Items;
        uint32_t Count = static_cast<uint32_t>(Vaults.size());
        Archive << Count;
        for(FOldVault & Vault : Vaults)
        {
            Archive << Vault.first << Vault.second;
        }
        std::array<bool, NUM_PREFAB_ITEMS> UsedPrefabs = {};
        Archive << UsedPrefabs;
    });
    return Archive.GetData();
}

} // namespace


TEST_F(FItemsTest, TakesOverItemsAndUsedPrefabs)
{
    AddPrefab("Durandal", 500);
    AddPrefab("Excalibur", 500);
    Dice.Expect({1});
    Items->SetVaultItem(Merlin, 0, Items->CreateRandom(0, Merlin, 0));

    FItem Old;
    Old.Id = FItemId(700);
    Old.Name = "Old";
    Items->TakeOver({Old}, {1});
    ASSERT_NE(Items->Find(FItemId(700)), nullptr);
    EXPECT_EQ(Items->Find(FItemId(700))->Name, "Old");
    EXPECT_EQ(Items->GetVault(Merlin), IItems::FVault());

    // Excalibur is used, Durandal is not any more.
    EXPECT_EQ(CreateRandom(0, 0, {2, 1}).Name, "Durandal");
    EXPECT_GT(Items->Add(Old).GetValue(), 700u);
}


TEST_F(FItemsTest, TheMerchantHasBooksOfHisOwn)
{
    AddPrefab("Durandal", 500, false, {0, 0, 0, 12, 0});
    Dice.Expect({1});
    const FItemId Id = Items->CreateRandomForBooks(0, {12, 12, 12, 12, 12}, 0);
    ASSERT_NE(Items->Find(Id), nullptr);
    EXPECT_EQ(Items->Find(Id)->Name, "Durandal");
}


TEST_F(FItemsTest, AddsAndRemoves)
{
    FItem Sword = MakeItem(999);
    Sword.Name = "Excalibur";
    const FItemId First = Items->Add(Sword);
    const FItemId Second = Items->Add(Sword);
    ASSERT_TRUE(First.IsValid());
    EXPECT_NE(First, Second);
    EXPECT_NE(First, FItemId(999));

    Sword.Id = First;
    ASSERT_NE(Items->Find(First), nullptr);
    EXPECT_EQ(*Items->Find(First), Sword);

    Items->Remove(First);
    EXPECT_EQ(Items->Find(First), nullptr);
    EXPECT_NE(Items->Find(Second), nullptr);
    EXPECT_EQ(Items->Find(FItemId()), nullptr);
    EXPECT_NE(Items->Add(Sword), First);
}


TEST_F(FItemsTest, ThereAreAtMost132)
{
    AddPrefab("Excalibur", 1000);
    std::vector<FItemId> All;
    for(size_t Count = 0; Count < MaxItemCount; Count++)
    {
        All.push_back(Items->Add(MakeItem(0)));
        ASSERT_TRUE(All.back().IsValid());
    }
    EXPECT_FALSE(Items->Add(MakeItem(0)).IsValid());

    // The numbers are used all the same, and so is the prefab.
    Dice.Expect({1});
    EXPECT_FALSE(Items->CreateRandom(0, Merlin, 0).IsValid());
    EXPECT_TRUE(Dice.IsUsedUp());
    Items->Remove(All[50]);
    EXPECT_TRUE(Items->Add(MakeItem(0)).IsValid());
    Items->Remove(All[51]);
    AddPrefab("Durandal", 1000);
    EXPECT_EQ(CreateRandom(0, 0, {1, 2}).Name, "Durandal");
}


TEST_F(FItemsTest, EachPrefabAppearsOnce)
{
    AddPrefab("Excalibur", 1000);
    AddPrefab("Durandal", 1000);
    const FItem Excalibur = CreateRandom(0, 0, {1});
    EXPECT_EQ(Excalibur.Name, "Excalibur");
    EXPECT_TRUE(Excalibur.Id.IsValid());
    EXPECT_EQ(Dice.GetAsked(), std::vector<int>{250});
    Items->Remove(Excalibur.Id);
    EXPECT_EQ(CreateRandom(0, 0, {1, 1, 2}).Name, "Durandal");
}


TEST_F(FItemsTest, APrefabMustFit)
{
    AddPrefab("Plain", 1000);
    AddPrefab("Special", 1000, true);
    EXPECT_EQ(CreateRandom(1, 0, {2, 1}).Name, "Plain");
    AddPrefab("Plain", 1000);
    EXPECT_EQ(CreateRandom(2, 0, {3, 2}).Name, "Special");

    // From half the limit to the limit, both included
    AddPrefab("TooCheap", 499);
    AddPrefab("TooExpensive", 1001);
    AddPrefab("Cheap", 500);
    AddPrefab("Expensive", 1000);
    EXPECT_EQ(CreateRandom(0, 1001 - 1, {4, 5, 6}).Name, "Cheap");
    EXPECT_EQ(CreateRandom(0, 1000, {4, 5, 7}).Name, "Expensive");
    EXPECT_EQ(CreateRandom(0, 0, {4}).Name, "TooCheap");

    AddPrefab("TwoLife", 1000, false, {0, 0, 0, 2, 0});
    AddPrefab("NoBooks", 1000);
    Wizards->AddBook(Merlin, sbr_Life);
    Wizards->AddBook(Merlin, sbr_Death);
    Wizards->AddBook(Merlin, sbr_Death);
    EXPECT_EQ(CreateRandom(0, 0, {8, 9}).Name, "NoBooks");
    Wizards->AddBook(Merlin, sbr_Life);
    EXPECT_EQ(CreateRandom(0, 0, {8}).Name, "TwoLife");
}


TEST_F(FItemsTest, WithoutAPrefabThePowersAreRolled)
{
    // Type mace, the last of 11 icons, +2 attack, +3 attack is refused, +1 defense
    const FItem Mace = CreateRandom(1, 30000, WithoutPrefab({2, 11, Attack + 2, Attack + 3, Defense + 1}));
    EXPECT_EQ(Mace.Type, it_Mace);
    EXPECT_EQ(Mace.Icon, 19);
    EXPECT_EQ(Mace.Attack, 2);
    EXPECT_EQ(Mace.Defense, 1);
    EXPECT_EQ(Mace.Name, "+2 Mace of Defense");
    EXPECT_EQ(Mace.Cost, 100 + 10 + 60);
    EXPECT_EQ(std::vector<int>(Dice.GetAsked().end() - 5, Dice.GetAsked().end()), (std::vector<int>{10, 11, 33, 33, 33}));
}


TEST_F(FItemsTest, TheTypeDecidesHowManyPowersAreRolled)
{
    const std::vector<int> Groups = {Attack + 1, Defense + 1, ToHit + 1, Moves + 1};
    for(int Type = 0; Type < ItemTypeCount; Type++)
    {
        const bool bHasFour = (Type == it_Sword) || (Type == it_Mace) || (Type == it_Staff) || (Type == it_Wand);
        std::vector<int> Rolls = {Type + 1, 1};
        Rolls.insert(Rolls.end(), Groups.begin(), Groups.end() - (bHasFour ? 0 : 1));
        const FItem Item = CreateRandom(2, 30000, WithoutPrefab(Rolls));
        EXPECT_EQ(Item.Type, Type);
        EXPECT_EQ(Item.Moves, bHasFour ? 2 : 0);
    }
}


TEST_F(FItemsTest, ARandomItemStopsWhenItIsTooExpensive)
{
    // The cost is checked after the power is in: 100 + 320 is over 400.
    EXPECT_EQ(CreateRandom(0, 400, WithoutPrefab({1, 1, SpellSave + 4})).Cost, 420);
    // A random limit of 800: 100 + 320 + 280 is below, with 240 more it is over.
    EXPECT_EQ(CreateRandom(0, 0, WithoutPrefab({1, 1, 1, SpellSave + 4, SpellSkill + 4, Resistance + 6})).Cost, 940);
}


TEST_F(FItemsTest, APlainItemHasNoExpensivePowers)
{
    // Index 21 costs 210.
    const FItem Item = CreateRandom(1, 30000, WithoutPrefab({1, 1, Resistance + 3, Resistance + 2, Attack + 1}));
    EXPECT_EQ(Item.Resistance, 2);
    EXPECT_EQ(Item.Attack, 1);
}


TEST_F(FItemsTest, APowerMustFitTheType)
{
    Tables.Powers[Attack].ItemTypes = AllTypes & ~(1u << it_Platemail);
    const FItem Plate = CreateRandom(1, 30000, WithoutPrefab({10, 1, Attack + 1, Attack + 2, Defense + 1}));
    EXPECT_EQ(Plate.Attack, 2);
}


TEST_F(FItemsTest, ARandomItemHasAtLeastOnePower)
{
    // 51 tries end it, but only with a power.
    std::vector<int> Rolls = {1, 1, Attack + 1};
    Rolls.insert(Rolls.end(), 50, Attack + 1);
    EXPECT_EQ(CreateRandom(0, 30000, WithoutPrefab(Rolls)).Name, "+1 Sword");

    Tables.Powers[Attack].ItemTypes = 0;
    Rolls = {1, 1};
    Rolls.insert(Rolls.end(), 70, Attack + 1);
    Rolls.push_back(Attack + 2);
    EXPECT_EQ(CreateRandom(0, 30000, WithoutPrefab(Rolls)).Name, "+2 Sword");
}


TEST_F(FItemsTest, CalculatesThePoints)
{
    const FItem Low = Calculate(it_Sword, {Attack, Defense, ToHit, Moves});
    EXPECT_EQ(Low.Attack, 1);
    EXPECT_EQ(Low.Defense, 1);
    EXPECT_EQ(Low.ToHit, 1);
    EXPECT_EQ(Low.Moves, 2);
    EXPECT_FALSE(Low.Id.IsValid());

    const FItem High = Calculate(it_Sword, {Defense - 1, ToHit - 1, Moves - 1, Resistance - 1});
    EXPECT_EQ(High.Attack, 6);
    EXPECT_EQ(High.Defense, 6);
    EXPECT_EQ(High.ToHit, 3);
    EXPECT_EQ(High.Moves, 8);

    const FItem Magic = Calculate(it_Staff, {SpellSkill - 1, SpellSkill + 1, Vampiric - 1, Flaming});
    EXPECT_EQ(Magic.Resistance, 6);
    EXPECT_EQ(Magic.SpellSkill, 10);
    EXPECT_EQ(Magic.SpellSave, 4);
    EXPECT_EQ(Magic.Powers, static_cast<uint32_t>(IP_FLAMING));
    EXPECT_EQ(Calculate(it_Staff, {Vampiric, Flaming}).Powers, static_cast<uint32_t>(IP_VAMPIRIC | IP_FLAMING));
}


TEST_F(FItemsTest, MailProtectsByItself)
{
    EXPECT_EQ(Calculate(it_Shield, {}).Defense, 0);
    EXPECT_EQ(Calculate(it_Chainmail, {}).Defense, 1);
    EXPECT_EQ(Calculate(it_Platemail, {}).Defense, 2);
    EXPECT_EQ(Calculate(it_Platemail, {Defense + 2}).Defense, 5);
}


TEST_F(FItemsTest, CalculatesTheCost)
{
    const std::array<int, ItemTypeCount> BaseCosts = {100, 100, 100, 100, 300, 200, 50, 100, 100, 300};
    for(int Type = 0; Type < ItemTypeCount; Type++)
    {
        EXPECT_EQ(Calculate(Type, {}).Cost, BaseCosts[static_cast<size_t>(Type)]);
    }
    EXPECT_EQ(Calculate(it_Sword, {5, 32, 33}).Cost, 100 + 50 + 320 + 330);
    // Double for the first 33
    EXPECT_EQ(Calculate(it_Misc, {5, 32, 33}).Cost, 50 + 100 + 640 + 330);
}


TEST_F(FItemsTest, ChargesCostTwentyTimesTheSpell)
{
    SetSpellCost(ESpell::Fireball, 15);
    FItemDesign Design = {it_Sword, 0, {FItemDesign::SpellChargesPower}, ESpell::Fireball, 3};
    const FItem Item = Items->Calculate(Design);
    EXPECT_EQ(Item.Cost, 100 + 900);
    EXPECT_EQ(Item.Spell, ESpell::Fireball);
    EXPECT_EQ(Item.SpellCharges, 3);

    // 16 bits
    SetSpellCost(ESpell::Fireball, 500);
    Design.SpellCharges = 4;
    EXPECT_EQ(Items->Calculate(Design).Cost, 100 + 40000 - 65536);
}


TEST_F(FItemsTest, NamesTellTheTypeAndTheLastPower)
{
    EXPECT_EQ(Calculate(it_Sword, {}).Name, "Sword");
    EXPECT_EQ(Calculate(it_Sword, {Attack + 2}).Name, "+3 Sword");
    EXPECT_EQ(Calculate(it_Sword, {Attack + 2, Defense}).Name, "+3 Sword of Defense");
    EXPECT_EQ(Calculate(it_Sword, {Defense, Resistance, ToHit}).Name, "Sword of Protection");
    EXPECT_EQ(Calculate(it_Sword, {Flaming, Attack, Vampiric}).Name, "+1 Sword of Flaming");
    EXPECT_EQ(Calculate(it_Wand, {SpellSave}).Name, "Wand of Power");
    EXPECT_EQ(Calculate(it_Wand, {SpellSkill}).Name, "Wand of Wizardry");
    EXPECT_EQ(Calculate(it_Wand, {ToHit}).Name, "Wand of Accuracy");
    EXPECT_EQ(Calculate(it_Wand, {Moves}).Name, "Wand of Speed");

    // Armor has its plus for defense.
    EXPECT_EQ(Calculate(it_Platemail, {Attack, Defense + 5}).Name, "+6 Plate of Strength");
    EXPECT_EQ(Calculate(it_Misc, {Attack, Defense}).Name, "Amulet of Defense");
}


TEST_F(FItemsTest, TheIconNamesTheMiscItems)
{
    const std::vector<std::pair<int, std::string>> Names =
    {
        {72, "Amulet"}, {77, "Amulet"}, {78, "Ring"}, {83, "Ring"}, {84, "Cloak"}, {89, "Cloak"}, {90, "Gauntlet"}, {93, "Gauntlet"},
        {94, "Helm"}, {100, "Helm"}, {101, "Orb"}, {106, "Orb"}
    };
    for(const auto & [Icon, Name] : Names)
    {
        EXPECT_EQ(Calculate(it_Misc, {}, Icon).Name, Name);
        EXPECT_EQ(Calculate(it_Sword, {}, Icon).Name, "Sword");
        EXPECT_EQ(Calculate(it_Misc, {}, Icon).Icon, Icon);
    }
}


TEST_F(FItemsTest, ALongNameLosesItsPlusAndItsEnd)
{
    Tables.Powers[Vampiric].Name = "abcdefghijklm";
    EXPECT_EQ(Calculate(it_Shield, {Defense, Vampiric}).Name, "+1 Shield of abcdefghijklm");    // 26 characters
    Tables.Powers[Vampiric].Name += "n";
    EXPECT_EQ(Calculate(it_Shield, {Defense, Vampiric}).Name, "Shield of abcdefghijklmn");
    EXPECT_EQ(Calculate(it_Shield, {Defense, Endless}).Name, "Shield of abcdefghijklmnopq");    // the first 30 without the plus
}


TEST_F(FItemsTest, TheNameHasTheSpellAndItsChargesWhenThereIsRoom)
{
    std::string & SpellName = Spells[static_cast<size_t>(ToIndex(ESpell::Fireball))].Name;
    FItemDesign Design = {it_Sword, 0, {Attack + 2, FItemDesign::SpellChargesPower}, ESpell::Fireball, 2};
    SpellName = "Fireball";
    EXPECT_EQ(Items->Calculate(Design).Name, "+3 Sword of Fireball x2");

    // Room is below 26 characters without the charges.
    Design.Powers = {FItemDesign::SpellChargesPower};
    SpellName = "abcdefghijklmnop";
    EXPECT_EQ(Items->Calculate(Design).Name, "Sword of abcdefghijklmnop x2");
    SpellName += "q";
    EXPECT_EQ(Items->Calculate(Design).Name, "Sword of abcdefghijklmnopq");
}


TEST(FItemSlots, WhatFitsWhere)
{
    const std::vector<std::pair<int, std::vector<int>>> Expected =
    {
        {ist_Sword_Slot, {it_Sword, it_Mace, it_Axe}},
        {ist_Bow_Slot, {it_Sword, it_Mace, it_Axe, it_Bow}},
        {ist_SwordStaff_Slot, {it_Sword, it_Mace, it_Axe, it_Staff, it_Wand}},
        {ist_Staff_Slot, {it_Staff, it_Wand}},
        {ist_Armor_Slot, {it_Shield, it_Chainmail, it_Platemail}},
        {ist_Misc_Slot, {it_Misc}}
    };
    for(const auto & [Slot, ExpectedTypes] : Expected)
    {
        std::vector<int> Types;
        for(int Type = 0; Type < ItemTypeCount; Type++)
        {
            if(FitsSlot(Type, Slot))
            {
                Types.push_back(Type);
            }
        }
        EXPECT_EQ(Types, ExpectedTypes) << Slot;
    }
}


TEST_F(FItemsTest, EveryWizardHasAVault)
{
    const FItemId Sword = Items->Add(MakeItem(0));
    const FItemId Shield = Items->Add(MakeItem(0, it_Shield));
    EXPECT_EQ(Items->GetVault(Merlin), IItems::FVault());

    Items->SetVaultItem(Merlin, 3, Sword);
    Items->SetVaultItem(Freya, 0, Shield);
    EXPECT_EQ(Items->GetVault(Merlin), (IItems::FVault{FItemId(), FItemId(), FItemId(), Sword}));
    EXPECT_EQ(Items->GetVault(Freya), (IItems::FVault{Shield, FItemId(), FItemId(), FItemId()}));

    Items->SetVaultItem(Merlin, 3, FItemId());
    EXPECT_EQ(Items->GetVault(Merlin), IItems::FVault());
    EXPECT_NE(Items->Find(Sword), nullptr);

    // An item that is gone is also gone from the vault.
    Items->Remove(Shield);
    EXPECT_EQ(Items->GetVault(Freya), IItems::FVault());
}


TEST_F(FItemsTest, LoadsWhatWasSaved)
{
    AddPrefab("Excalibur", 1000);
    AddPrefab("Durandal", 1000);
    const FItem Excalibur = CreateRandom(0, 0, {1});
    Items->SetVaultItem(Freya, 2, Excalibur.Id);
    const std::vector<uint8_t> Data = Save(*Items);

    Items = CreateItems(Tables, Spells, *Wizards, Dice, Ids);
    Items->Add(MakeItem(0));
    ASSERT_TRUE(Load(Data, *Items));
    ASSERT_NE(Items->Find(Excalibur.Id), nullptr);
    EXPECT_EQ(*Items->Find(Excalibur.Id), Excalibur);
    EXPECT_EQ(Items->GetVault(Freya)[2], Excalibur.Id);
    EXPECT_EQ(Save(*Items), Data);
    // It still knows which prefabs were in the game.
    EXPECT_EQ(CreateRandom(0, 0, {1, 2}).Name, "Durandal");
}


TEST_F(FItemsTest, RefusesDamagedSaves)
{
    Items->SetVaultItem(Merlin, 1, Items->Add(MakeItem(0)));
    const std::vector<uint8_t> Good = Save(*Items);
    for(size_t Size = 0; Size < Good.size(); Size++)
    {
        EXPECT_FALSE(Load(std::vector<uint8_t>(Good.begin(), Good.begin() + static_cast<std::ptrdiff_t>(Size)), *Items)) << Size;
    }
    for(size_t Position = 0; Position < Good.size(); Position++)
    {
        std::vector<uint8_t> Damaged = Good;
        Damaged[Position] = static_cast<uint8_t>(Damaged[Position] ^ 0x81);
        EXPECT_FALSE(Load(Damaged, *Items)) << Position;
    }
}


TEST_F(FItemsTest, RefusesImpossibleValues)
{
    const IItems::FVault Vault = {FItemId(1)};
    EXPECT_TRUE(Load(SaveUnchecked({MakeItem(1), MakeItem(2)}, {{Merlin, Vault}, {Freya, {}}}), *Items));

    EXPECT_FALSE(Load(SaveUnchecked({MakeItem(1), MakeItem(1)}, {}), *Items));
    EXPECT_FALSE(Load(SaveUnchecked({MakeItem(0)}, {}), *Items));
    EXPECT_FALSE(Load(SaveUnchecked({MakeItem(1, -1)}, {}), *Items));
    EXPECT_FALSE(Load(SaveUnchecked({MakeItem(1, ItemTypeCount)}, {}), *Items));
    EXPECT_FALSE(Load(SaveUnchecked({MakeItem(2)}, {{Merlin, Vault}}), *Items));
    EXPECT_FALSE(Load(SaveUnchecked({}, {{Merlin, {}}, {Merlin, {}}}), *Items));
    EXPECT_FALSE(Load(SaveUnchecked({}, {{FWizardId(), {}}}), *Items));

    std::vector<FItem> TooMany;
    for(size_t Count = 1; Count <= MaxItemCount; Count++)
    {
        TooMany.push_back(MakeItem(static_cast<uint32_t>(Count)));
    }
    EXPECT_TRUE(Load(SaveUnchecked(TooMany, {}), *Items));
    TooMany.push_back(MakeItem(1000));
    EXPECT_FALSE(Load(SaveUnchecked(TooMany, {}), *Items));
}
