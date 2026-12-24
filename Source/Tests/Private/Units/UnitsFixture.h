// The module with fakes around it, for tests that do not need the old game.

#ifndef TESTS_UNITS_FIXTURE_H
#define TESTS_UNITS_FIXTURE_H

#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "IUnits.h"
#include "IWizards.h"
#include "RandomGenerator.h"

#include "Support/EmptyModules.h"

namespace UnitFakes
{

// Gives the rolls it was told to, and remembers what was asked for.
class FScriptedRandom final : public IRandom
{
public:
    int Roll(int Sides) override
    {
        AskedSides.push_back(Sides);
        if(AskedSides.size() > Rolls.size())
        {
            ADD_FAILURE() << "more rolls than expected";
            return 1;
        }
        return Rolls[AskedSides.size() - 1];
    }

    std::vector<int> Rolls;
    std::vector<int> AskedSides;
};


class FFakeHeroes final : public FEmptyHeroes
{
public:
    const FHero & Get(FWizardId Wizard, EUnitType Type) const override { return Heroes[{Wizard, Type}]; }
    void Set(FWizardId Wizard, EUnitType Type, const FHero & Hero) override { Heroes[{Wizard, Type}] = Hero; }

    std::optional<EUnitType> PickRandom(FWizardId, EClass Class, bool bIsFree, int) override
    {
        return ((Class == EClass::Hero) && bIsFree) ? std::optional(EUnitType::HeroBard) : std::nullopt;
    }

private:
    mutable std::map<std::pair<FWizardId, EUnitType>, FHero> Heroes;
};


class FFakeItems final : public FEmptyItems
{
public:
    FItemId Add(const FItem & Item) override
    {
        Items.push_back(Item);
        Items.back().Id = FItemId(static_cast<uint32_t>(1000 + Items.size()));
        return Items.back().Id;
    }

    void Remove(FItemId Item) override { Removed.push_back(Item); }

    const FItem * Find(FItemId Item) const override
    {
        for(const FItem & Candidate : Items)
        {
            if(Candidate.Id == Item)
            {
                return &Candidate;
            }
        }
        return nullptr;
    }

    std::vector<FItemId> Removed;

private:
    std::vector<FItem> Items;
};

} // namespace UnitFakes


class FUnitsTest : public testing::Test
{
protected:
    void Teach(FUnitId Unit, int Experience, const FOverlandEnchantmentSet & Enchantments)
    {
        Units->AddExperience(Unit, Experience);
        Units->UpdateLevel(Unit, Enchantments);
    }

    static constexpr EUnitType Soldier = EUnitType::BarbarianSwordsmen;
    static constexpr EUnitType Ship = EUnitType::Galley;
    static constexpr EUnitType Monster = EUnitType::Skeletons;      // of Death
    static constexpr EUnitType Shaman = EUnitType::BarbarianShaman; // a healer
    static constexpr EUnitType Bard = EUnitType::HeroBard;
    static constexpr EUnitType Sage = EUnitType::HeroSage;

    static constexpr FMapPosition Home = {{10, 20}, EPlane::Arcanus};
    static constexpr FMapPosition BelowHome = {{10, 20}, EPlane::Myrror};
    static constexpr FMapPosition Elsewhere = {{11, 20}, EPlane::Arcanus};

    FUnitsTest()
    {
        Info(Soldier) = {.Race = ERace::Barbarian, .Cost = 30, .Upkeep = 3, .Figures = 6, .Hits = 1, .Moves = 2, .Sight = 1, .RangedType = -1};
        Info(Ship) = {.Cost = 60, .Upkeep = 2, .Figures = 1, .Hits = 20, .Moves = 6, .TransportCapacity = 5, .RangedType = 20, .MoveFlags = MV_SAILING};
        Info(Monster) = {.Race = ERace::Death, .Cost = 25, .Upkeep = 5, .Figures = 6, .Hits = 1, .Moves = 2, .RangedType = -1, .Abilities = UA_FANTASTIC};
        Info(Shaman) = {.Cost = 40, .Upkeep = 1, .Figures = 4, .Hits = 1, .Moves = 2, .RangedType = 35, .Abilities = UA_HEALER};
        Info(Bard) = {.Cost = 200, .Upkeep = 4, .Figures = 1, .Hits = 5, .Moves = 4, .RangedType = -1};
        Info(Sage) = {.Cost = 200, .Upkeep = 4, .Figures = 1, .Hits = 5, .Moves = 4, .RangedType = 30};
        Info(EUnitType::HeroChosen) = {.Cost = 600, .Upkeep = 12, .Figures = 1, .Hits = 12, .Moves = 4, .RangedType = -1};
    }

    FUnitTypeInfo & Info(EUnitType Type) { return UnitTypes[static_cast<size_t>(ToIndex(Type))]; }

    static FNewUnit FromTown(EUnitType Type, FWizardId Owner, int Weapons = wq_Normal)
    {
        FNewUnit NewUnit = WithExperience(Type, Owner, 0);
        NewUnit.Weapons = Weapons;
        NewUnit.bIsFromTown = true;
        return NewUnit;
    }

    static FNewUnit WithExperience(EUnitType Type, FWizardId Owner, int Experience)
    {
        FNewUnit NewUnit;
        NewUnit.Type = Type;
        NewUnit.Owner = Owner;
        NewUnit.Position = Home;
        NewUnit.Experience = Experience;
        return NewUnit;
    }

    FUnitId Add(EUnitType Type, FMapPosition Position = Home, FWizardId Owner = FWizardId())
    {
        FNewUnit NewUnit = WithExperience(Type, Owner, 0);
        NewUnit.Position = Position;
        const std::optional<FUnitId> Id = Units->Create(NewUnit, None);
        EXPECT_TRUE(Id.has_value());
        return Id.value_or(FUnitId());
    }

    FUnitId AddSoldier(FWizardId Owner) { return Add(Soldier, Home, Owner); }

    FUnitId AddHero(FWizardId Owner, EUnitType Type = Bard, uint32_t Abilities = 0, int Level = 0)
    {
        FHero Hero;
        Hero.Name = "Serena";
        Hero.Abilities = Abilities;
        Hero.Level = Level;
        Heroes.Set(Owner, Type, Hero);
        const std::optional<FUnitId> Id = Units->Hire(Owner, Type, Home);
        EXPECT_TRUE(Id.has_value());
        return Id.value_or(FUnitId());
    }

    FItemId GiveItem(FUnitId Hero, uint32_t Powers, int Moves = 0, int Slot = 0)
    {
        FItem Item;
        Item.Powers = Powers;
        Item.Moves = Moves;
        const FItemId Id = Items.Add(Item);
        Units->SetHeroItem(Hero, Slot, Id);
        return Id;
    }

    // Changes a unit in a way the interface has no method for.
    template<typename TChange>
    void Edit(FUnitId Id, TChange Change)
    {
        std::vector<FUnit> All;
        for(const FUnitId Unit : Units->GetAll())
        {
            All.push_back(Get(Unit));
            if(Unit == Id)
            {
                Change(All.back());
            }
        }
        Units = Make(All);
    }

    std::unique_ptr<IUnits> Make(std::vector<FUnit> All = {})
    {
        return CreateUnits(UnitTypes, *Wizards, Heroes, Items, Random, Ids, Events, std::move(All));
    }

    FUnit Get(FUnitId Id) const
    {
        const FUnit * Unit = Units->Find(Id);
        EXPECT_NE(Unit, nullptr);
        return (Unit != nullptr) ? *Unit : FUnit();
    }

    static FOverlandEnchantmentSet With(FWizardId Wizard, EOverlandEnchantment Enchantment)
    {
        FOverlandEnchantmentSet Result;
        Result.Add(Wizard, Enchantment);
        return Result;
    }

    const FOverlandEnchantmentSet None;
    const FSpellTable Spells;
    FUnitTypeTable UnitTypes = FUnitTypeTable(NUM_UNIT_TYPES);
    FIdGenerator Ids;
    FGameEvents Events;
    UnitFakes::FScriptedRandom Random;
    UnitFakes::FFakeHeroes Heroes;
    UnitFakes::FFakeItems Items;
    std::unique_ptr<IWizards> Wizards = CreateWizards(Spells, Ids);
    const FWizardId Merlin = Wizards->Add(FWizard());
    const FWizardId Raven = Wizards->Add(FWizard());
    std::unique_ptr<IUnits> Units = Make();
};

#endif // TESTS_UNITS_FIXTURE_H
