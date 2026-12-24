// Towns next to the old functions they replace: the same world in both, and rare things put into the old one.

#ifndef TESTS_TOWNS_OLD_WORLD_H
#define TESTS_TOWNS_OLD_WORLD_H

#include <cstddef>
#include <cstdint>
#include <memory>
#include <random>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "ITownMap.h"
#include "ITowns.h"
#include "IUnits.h"
#include "IWizards.h"
#include "OldGameBridge.h"

#include "MOM_DAT.h"

#include "Support/EmptyModules.h"

namespace TownFakes
{

// Everything the functions here change. Much faster than a snapshot of the whole world.
class FOldState
{
public:
    FOldState();
    void Restore() const;

private:
    struct FCopy
    {
        void * Data = nullptr;
        std::vector<char> Bytes;
    };

    std::vector<FCopy> Copies;
    uint32_t Seed;
};


// The bridge gives half the food for a shared square already, but the module does that itself, as for everything else on a square.
class FLandWithAllFood final : public ITownMap
{
public:
    FTownSquare GetSquare(FMapPosition Position) const override;
    int GetTradePercent(FMapPosition Position) const override { return OldGameBridge::GetTownMap().GetTradePercent(Position); }
    bool AreConnectedByRoad(FMapPosition First, FMapPosition Second) const override
    {
        return OldGameBridge::GetTownMap().AreConnectedByRoad(First, Second);
    }
};


// The new module, filled from the old world, with the new units
struct FNewTowns
{
    FNewTowns();

    std::vector<FTown> GetAll() const;
    int CountReports(FTownReport::EKind Kind, FWizardId Owner) const;

    const FLandWithAllFood Land;
    const FOverlandEnchantmentSet Enchantments = OldGameBridge::ReadOverlandEnchantments();
    const FTownInput Input;
    const FGameSettings Settings = OldGameBridge::ReadSettings();
    const std::unique_ptr<IWizards> Wizards = OldGameBridge::CreateWizards();
    const std::unique_ptr<IRandom> Generator = OldGameBridge::CreateRandom();
    FEmptyHeroes Heroes;
    FEmptyItems Items;
    FIdGenerator Ids;
    FGameEvents Events;
    std::vector<FTownReport> Reports;
    FDelegateHandle Listener;
    std::unique_ptr<IUnits> Units;
    std::unique_ptr<ITowns> Towns;
};


FCityId ToTownId(int Slot);
const FTownTables & GetTownTables();
const FUnitTypeTable & GetUnitTypes();
// Also of wizards whose fortress is gone. Their race still counts for the unrest.
std::vector<FCapital> ReadAllCapitals();
// The IDs of the old game are the slots, which shift when a town goes. A queue that says no more than the product counts for nothing.
std::vector<FTown> ToComparable(std::vector<FTown> Towns);
void ExpectSameTowns(const std::vector<FTown> & New, const std::vector<FTown> & Old);


class FOldWorldTest : public testing::TestWithParam<int>
{
protected:
    // 0 to Count - 1. Not the generator of the game, which must stay as it is.
    int Pick(int Count) { return static_cast<int>(Dice() % static_cast<uint32_t>(Count)); }
    bool Maybe(int Percent) { return Pick(100) < Percent; }

    void AddWhatIsRare();
    // Full squares: the old code sends a unit of a wizard away to another square, which the new one can not do.
    void MakeRoomInTowns();
    void FillQueue(int Slot);
    void AddUnits(int Count);       // until there are so many

    std::mt19937 Dice{static_cast<uint32_t>(GetParam())};

private:
    void ChangeWizards();
    void ChangeEvents();
    void ChangeLand();
    void MoveTowns();
    void ChangeTown(int Slot);
    void FillGarrisons();
    int PickProduct(int Slot);
};

} // namespace TownFakes

#endif // TESTS_TOWNS_OLD_WORLD_H
