// The module with fakes around it, for tests that do not need the old game.

#ifndef TESTS_TOWNS_FIXTURE_H
#define TESTS_TOWNS_FIXTURE_H

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <utility>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "ITownMap.h"
#include "ITowns.h"
#include "IUnits.h"
#include "IWizards.h"
#include "RandomGenerator.h"

#include "Support/EmptyModules.h"

namespace TownFakes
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


// The same square everywhere, with exceptions
class FFakeMap final : public ITownMap
{
public:
    FTownSquare GetSquare(FMapPosition Position) const override
    {
        const auto Exception = std::find_if(Exceptions.begin(), Exceptions.end(), [Position](const auto & Entry) { return Entry.first == Position; });
        return (Exception != Exceptions.end()) ? Exception->second : Everywhere;
    }
    int GetTradePercent(FMapPosition) const override { return TradePercent; }
    std::vector<FMapPosition> GetConnectedTowns(FMapPosition Position) const override
    {
        std::vector<FMapPosition> Connected;
        for(const auto & [First, Second] : Roads)
        {
            if(First == Position)
            {
                Connected.push_back(Second);
            }
        }
        return Connected;
    }

    FTownSquare Everywhere;
    std::vector<std::pair<FMapPosition, FTownSquare>> Exceptions;
    std::vector<std::pair<FMapPosition, FMapPosition>> Roads;
    int TradePercent = 0;
};


class FFakeUnits final : public FEmptyUnits
{
public:
    std::optional<FUnitId> Create(const FNewUnit & NewUnit, const FOverlandEnchantmentSet &) override
    {
        Asked.push_back(NewUnit);
        if(bIsFull)
        {
            return std::nullopt;
        }
        return Add(NewUnit.Type, NewUnit.Owner, NewUnit.Position);
    }

    FUnitId Add(EUnitType Type, FWizardId Owner, FMapPosition Position)
    {
        FUnit Unit;
        Unit.Id = FUnitId(static_cast<uint32_t>(1000 + Units.size()));
        Unit.Type = Type;
        Unit.Owner = Owner;
        Unit.Position = Position;
        Units.push_back(Unit);
        return Unit.Id;
    }

    void Remove(FUnitId Unit, EUnitLoss) override
    {
        Removed.push_back(Unit);
        std::erase_if(Units, [Unit](const FUnit & Candidate) { return Candidate.Id == Unit; });
    }

    const FUnit * Find(FUnitId Unit) const override
    {
        const auto Found = std::find_if(Units.begin(), Units.end(), [Unit](const FUnit & Candidate) { return Candidate.Id == Unit; });
        return (Found != Units.end()) ? &*Found : nullptr;
    }

    std::vector<FUnitId> GetAll() const override
    {
        std::vector<FUnitId> Result;
        for(const FUnit & Unit : Units)
        {
            Result.push_back(Unit.Id);
        }
        return Result;
    }

    int GetCount() const override { return static_cast<int>(Units.size()) + DeadCount; }

    // As the real one: units in a tower are on both planes
    std::vector<FUnitId> GetAt(FMapPosition Position) const override
    {
        std::vector<FUnitId> Result;
        for(const FUnit & Unit : Units)
        {
            if((Unit.Position.Square == Position.Square) && ((Unit.Position.Plane == Position.Plane) || Unit.bIsInTower))
            {
                Result.push_back(Unit.Id);
            }
        }
        return Result;
    }

    std::optional<FUnitId> FindWeakestOfTooMany(FMapPosition Position) const override
    {
        const std::vector<FUnitId> Present = GetAt(Position);
        return (static_cast<int>(Present.size()) > StackLimit) ? std::optional(Present.front()) : std::nullopt;
    }

    std::vector<FUnit> Units;
    std::vector<FNewUnit> Asked;
    std::vector<FUnitId> Removed;
    int StackLimit = 9;
    int DeadCount = 0;          // of this turn, which only count for the limit
    bool bIsFull = false;
};

} // namespace TownFakes


// All land gives one food per square, so 21 for a town, and nothing else. All races are alike, and buildings are independent of each other,
// except for a few.
class FTownsTest : public testing::Test
{
protected:
    static constexpr FMapPosition Home = {{10, 20}, EPlane::Arcanus};
    static constexpr FMapPosition Corner = {{8, 18}, EPlane::Arcanus};      // not worked by a town at Home
    static constexpr FMapPosition FarAway = {{40, 20}, EPlane::Arcanus};
    static constexpr FMapPosition OnMyrror = {{10, 20}, EPlane::Myrror};

    static constexpr EUnitType Soldier = EUnitType::BarbarianSwordsmen;
    static constexpr EUnitType Settlers = EUnitType::BarbarianSettlers;
    static constexpr EUnitType Ship = EUnitType::Galley;                    // of any race

    static constexpr FProduct TradeGoods = {FProduct::EKind::TradeGoods, EBuilding::None, EUnitType::HeroDwarf};
    static constexpr FProduct Housing = {FProduct::EKind::Housing, EBuilding::None, EUnitType::HeroDwarf};
    static constexpr FProduct Repeat = {FProduct::EKind::Repeat, EBuilding::None, EUnitType::HeroDwarf};
    static constexpr FProduct Undecided = {FProduct::EKind::Undecided, EBuilding::None, EUnitType::HeroDwarf};

    using FEdit = std::function<void(FTown &)>;

    FTownsTest()
    {
        for(FBuildingInfo & Info : Tables.Buildings)
        {
            Info.Cost = 100;
        }
        Building(EBuilding::Temple).Needs = {EBuilding::Shrine, EBuilding::None};
        Building(EBuilding::Temple).Replaces = EBuilding::Shrine;
        Building(EBuilding::Parthenon).Needs = {EBuilding::Temple, EBuilding::None};
        Building(EBuilding::Parthenon).Replaces = EBuilding::Temple;
        Building(EBuilding::Sawmill).NeedsTerrain = ETownTerrain::Forest;
        Building(EBuilding::ShipwrightsGuild).NeedsTerrain = ETownTerrain::Water;
        for(FRaceInfo & Race : Tables.Races)
        {
            Race.Unrest.assign(NUM_RACES, 0);
        }
        Tables.TaxUnrest = {0, 10, 20, 30, 45, 60, 75};
        Unit(Soldier) = {.Race = ERace::Barbarian, .Cost = 60, .Needs = {EBuilding::Barracks, EBuilding::Smithy}};
        Unit(Settlers) = {.Race = ERace::Barbarian, .Cost = 60, .Abilities = UA_CREATEOUTPOST};
        Unit(Ship) = {.Race = ERace::Any, .Cost = 60, .TransportCapacity = 2};
        Map.Everywhere.FoodHalves = 4;

        Listener = Events.Add([this](const FGameEvent & Event) { Reports.push_back(std::get<FTownReport>(Event)); });
    }

    FBuildingInfo & Building(EBuilding Which) { return Tables.Buildings[static_cast<size_t>(ToIndex(Which))]; }
    FUnitTypeInfo & Unit(EUnitType Type) { return UnitTypes[static_cast<size_t>(ToIndex(Type))]; }

    // A town of Merlin with half of the people on the fields, that works on a Bank
    FCityId Add(int Population, FMapPosition Position = Home, const FEdit & Change = {})
    {
        const std::optional<FCityId> Id = Towns->Found(Position, ERace::Barbarian, Merlin, Input);
        EXPECT_TRUE(Id.has_value());
        const FCityId Town = Id.value_or(FCityId());
        Edit(Town, [=](FTown & Edited)
        {
            Edited.Population = Population;
            Edited.Farmers = Population / 2;
            Edited.Size = (Population + 3) / 4;
            Edited.Output.Food = Population;
            Edited.Product = FProduct::Make(EBuilding::Bank);
        });
        if(Change)
        {
            Edit(Town, Change);
        }
        return Town;
    }

    void Edit(FCityId Id, const FEdit & Change)
    {
        FTown Edited = Get(Id);
        Change(Edited);
        Towns->Overwrite(Edited);
    }

    void SetState(FCityId Id, EBuilding Which, EBuildingState State = EBuildingState::Built)
    {
        Edit(Id, [=](FTown & Edited) { Edited.Buildings[static_cast<size_t>(ToIndex(Which))] = State; });
    }

    const FTown & Get(FCityId Id) const
    {
        static const FTown Nobody;
        const FTown * Town = Towns->Find(Id);
        EXPECT_NE(Town, nullptr);
        return (Town != nullptr) ? *Town : Nobody;
    }

    EBuildingState GetState(FCityId Id, EBuilding Which) const { return Get(Id).Buildings[static_cast<size_t>(ToIndex(Which))]; }

    void PutAt(FMapPosition Position, const std::function<void(FTownSquare &)> & Change)
    {
        FTownSquare Square = Map.GetSquare(Position);
        Change(Square);
        Map.Exceptions.insert(Map.Exceptions.begin(), {Position, Square});
    }

    std::unique_ptr<ITowns> Make() { return CreateTowns(Tables, UnitTypes, Settings, *Wizards, Units, Random, Ids, Events); }

    std::vector<FTownReport::EKind> GetReportKinds() const
    {
        std::vector<FTownReport::EKind> Kinds;
        std::transform(Reports.begin(), Reports.end(), std::back_inserter(Kinds), [](const FTownReport & Report) { return Report.Kind; });
        return Kinds;
    }

    FTownTables Tables = {std::vector<FBuildingInfo>(NUM_BUILDINGS), std::vector<FRaceInfo>(NUM_RACES), {}};
    FUnitTypeTable UnitTypes = FUnitTypeTable(static_cast<size_t>(ToIndex(EUnitType::Count)));
    FGameSettings Settings;
    const FSpellTable Spells;
    FIdGenerator Ids;
    FGameEvents Events;
    std::vector<FTownReport> Reports;
    FDelegateHandle Listener;
    TownFakes::FScriptedRandom Random;
    TownFakes::FFakeUnits Units;
    TownFakes::FFakeMap Map;
    FOverlandEnchantmentSet Enchantments;
    FTownInput Input{Map, Enchantments};
    std::unique_ptr<IWizards> Wizards = CreateWizards(Spells, Ids);
    const FWizardId Merlin = Wizards->Add(FWizard());
    const FWizardId Raven = Wizards->Add(FWizard());
    std::unique_ptr<ITowns> Towns = Make();
};

#endif // TESTS_TOWNS_FIXTURE_H
