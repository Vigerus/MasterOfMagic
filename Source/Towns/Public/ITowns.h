#ifndef TOWNS_I_TOWNS_H
#define TOWNS_I_TOWNS_H

#include <array>
#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "CityEnchantments.h"
#include "GameActions.h"
#include "GameEvents.h"
#include "GameIds.h"
#include "GameSettings.h"
#include "MapPosition.h"
#include "OverlandEnchantmentSet.h"
#include "StaticData.h"
#include "TownData.h"
#include "TownDefs.h"

class IRandom;
class ITownMap;
class IUnits;
class IWizards;

// Per turn. Everything stays below 256, because the original keeps it in one byte.
struct FTownOutput
{
    int Food = 0;
    int Production = 0;
    int Gold = 0;
    int Upkeep = 0;             // gold for the buildings
    int Research = 0;
    int Power = 0;

    bool operator==(const FTownOutput &) const = default;

    void Serialize(FArchive & Archive) { Archive << Food << Production << Gold << Upkeep << Research << Power; }
};

struct FTown
{
    FCityId Id;
    std::string Name;
    ERace Race = ERace::Barbarian;
    FMapPosition Position;
    FWizardId Owner;                                                    // none: an independent town

    int Population = 0;                                                 // in thousands, 0 is an outpost
    int Growth = 0;                                                     // to the next thousand, 100 is enough. Of an outpost: its houses, 10 make it a town.
    int Size = 0;                                                       // 0 outpost to 5 capital. Kept, because the original does not always update it.
    int Farmers = 0;                                                    // the others are workers, and rebels

    std::array<EBuildingState, NUM_BUILDINGS> Buildings = {};           // index: ToIndex(EBuilding)
    int BuildingCount = 0;                                              // finished so far
    bool bHasSoldBuilding = false;                                      // in this turn

    std::array<FWizardId, NUM_CITY_ENCHANTMENTS> Enchantments = {};     // who has cast it. Index: ToIndex(ECityEnchantment). Without Nightshade.
    int NightshadeCount = 0;

    FProduct Product;
    int Production = 0;                                                 // spent on the product so far
    std::vector<FProduct> Queue;                                        // starts with the product. Empty: made from the product when it is needed.

    FTownOutput Output;                                                 // as of the last Update()
    std::vector<FWizardId> KnownBy;                                     // computer players that have found the town, sorted

    bool IsOutpost() const { return Population == 0; }
    // Built or replaced by a better one
    bool Has(EBuilding Building) const
    {
        const EBuildingState State = Buildings[static_cast<size_t>(ToIndex(Building))];
        return (State == EBuildingState::Built) || (State == EBuildingState::Replaced);
    }
    bool Has(ECityEnchantment Enchantment) const { return Enchantments[static_cast<size_t>(ToIndex(Enchantment))].IsValid(); }

    bool operator==(const FTown &) const = default;

    void Serialize(FArchive & Archive);
};

// Where a wizard rules from. The people of other races do not like it.
struct FCapital
{
    FWizardId Wizard;
    FMapPosition Position;
    ERace Race = ERace::Barbarian;
    bool bHasFortress = true;           // changes nothing here: also without it the town is the capital, and its race counts for unrest

    bool operator==(const FCapital &) const = default;

    void Serialize(FArchive & Archive) { Archive << Wizard << Position << Race << bHasFortress; }
};

// What towns need from modules that come after this one
struct FTownInput
{
    const ITownMap & Map;
    const FOverlandEnchantmentSet & Enchantments;

    // Events
    bool bIsManaShort = false;
    bool bIsGoodMoon = false;
    bool bIsBadMoon = false;
    std::optional<FCityId> GrowingTown = {};         // of the Population Boom
};

// Deprecated, bonuses of the original AI in percent. 100 for everyone else.
struct FTownBonus
{
    int PopulationGrowth = 100;
    int Food = 100;
    int Production = 100;
    int Gold = 100;
    int Upkeep = 100;
    int Research = 100;
    int Power = 100;

    void Serialize(FArchive & Archive) { Archive << PopulationGrowth << Food << Production << Gold << Upkeep << Research << Power; }
};

// What all towns of a wizard give per turn
struct FTownTotals
{
    int Gold = 0;               // after the upkeep of buildings
    int SpareFood = 0;
    int SpareFoodHalves = 0;    // half the spare food of each town, rounded down per town, is sold
    int Power = 0;
    int Research = 0;
};

enum class ESellResult
{
    Possible,
    NotThere,
    AlreadySoldOne,             // only one per turn
    NeededByBuilding,           // see FSellAnswer::NeededBy
    NeededByProduct             // possible, but the town stops working on its product
};

struct FSellAnswer
{
    ESellResult Result = ESellResult::Possible;
    EBuilding NeededBy = EBuilding::None;
    int Gold = 0;
};

struct FTownGrowth
{
    int Growth = 0;         // less than 0 when people starve
    int Farmers = 0;        // the original corrects them when it looks at Housing. Only the answer has it, the town stays as it is.
};

// For the windows that show where a resource comes from
enum class ETownResource
{
    Food,
    Production,
    Gold,
    Power,
    Research
};

constexpr size_t MaximumTownDetails = 15;
// In the order of the labels of the original. Original bugs: they are not always what the town earns, see TownDetails.cpp.
using FTownDetails = std::array<int, MaximumTownDetails>;

// Who decides what the towns of a wizard work on
enum class ETownLeader
{
    Person,             // the queue, and Housing at its end
    PersonWithVizier,   // the queue, and Undecided at its end
    Computer            // Undecided after every product, or at the end of a queue when it was given one
};

// What Grow() leaves to others, at the moment it happens. Each may be empty.
struct FTownTurnCalls
{
    std::function<void(FCityId)> AfterTown;             // its enchantments, which belong to Spells
    std::function<void(FUnitId)> HasNoRoom;             // a new unit has filled the town, and this one has to leave
    std::function<void(FCityId)> ChooseProduct;         // the Grand Vizier leads this town, and it is Undecided. Can be an outpost, after settlers have emptied the town before it.
    std::function<void(const FTown &)> TownIsGone;      // deserted, or emptied by settlers. As it was at the end, its ID is no longer found.
};

// All towns and outposts.
class ITowns
{
public:
    virtual ~ITowns() = default;

    // None when it is not there (any more). Do not keep the pointer.
    virtual const FTown * Find(FCityId Town) const = 0;
    // In the order they were founded. Random numbers and choices depend on it.
    virtual std::vector<FCityId> GetAll() const = 0;
    virtual std::optional<FCityId> FindAt(FMapPosition Position) const = 0;
    virtual std::optional<FCapital> GetCapital(FWizardId Wizard) const = 0;
    virtual void SetCapital(const FCapital & Capital) = 0;

    // Values that follow from the data, always calculated new
    virtual FTownOutput CalculateOutput(FCityId Town, const FTownInput & Input) const = 0;
    virtual int GetRebels(FCityId Town, const FTownInput & Input) const = 0;
    virtual int GetMaximumPopulation(FCityId Town, const FTownInput & Input) const = 0;
    virtual int GetMinimumFarmers(FCityId Town, const FTownInput & Input) const = 0;
    virtual FTownGrowth GetPopulationGrowth(FCityId Town, const FTownInput & Input) const = 0;
    // As the town is. After Update() its farmers are right.
    virtual FTownDetails GetDetails(FCityId Town, ETownResource Resource, const FTownInput & Input) const = 0;
    virtual FTownTotals GetTotals(FWizardId Wizard) const = 0;          // from FTown::Output
    virtual int GetEnchantmentUpkeep(FWizardId Wizard) const = 0;       // mana, for all town enchantments of the wizard
    virtual int GetEnchantmentUpkeep(FCityId Town, FWizardId Wizard) const = 0;     // only for those in this town

    // Products. Queue: what is finished before it.
    virtual bool CanProduce(FCityId Town, const FProduct & Product, const std::vector<FProduct> & Queue, const FTownInput & Input) const = 0;
    // Only the land: whether the town has it already, or what it needs besides, does not count.
    virtual bool HasLandFor(FCityId Town, EBuilding Building, const ITownMap & Map) const = 0;
    virtual int GetCost(FCityId Town, const FProduct & Product, const FTownInput & Input) const = 0;
    virtual int GetCostToBuy(FCityId Town, const FTownInput & Input) const = 0;
    virtual FSellAnswer CanSell(FCityId Town, EBuilding Building) const = 0;

    // What a player can do with a town
    virtual EActionResult SetFarmers(FCityId Town, int Farmers, const FTownInput & Input) = 0;
    virtual EActionResult SetQueue(FCityId Town, const std::vector<FProduct> & Queue, const FTownInput & Input) = 0;
    // Makes a queue from the product when the town has none that starts with it.
    virtual void SynchronizeQueue(FCityId Town) = 0;
    // After losing buildings: the queue without what the town can not make any more. Not for computer players, who choose anew.
    virtual void DropImpossibleProducts(FCityId Town, const FTownInput & Input) = 0;
    virtual EActionResult Buy(FCityId Town, const FTownInput & Input) = 0;
    virtual EActionResult Sell(FCityId Town, EBuilding Building, const FTownInput & Input) = 0;
    virtual void SetName(FCityId Town, const std::string & Name) = 0;

    // What others do to a town. None when there are too many already. The settlers are up to the caller.
    virtual std::optional<FCityId> Found(FMapPosition Position, ERace Race, FWizardId Owner, const FTownInput & Input) = 0;
    virtual void Destroy(FCityId Town) = 0;
    // Enchantments of the old owner end. Whether a wizard is defeated is up to the caller, who has to ask first.
    virtual void SetOwner(FCityId Town, FWizardId Owner, const FTownInput & Input) = 0;
    // In a battle, or by a spell. Percent: the chance of each building. Gives the buildings that were lost. The town can be gone afterwards.
    virtual std::vector<EBuilding> Damage(FCityId Town, int PopulationLost, int Percent, const FTownInput & Input) = 0;
    virtual bool RemoveBuilding(FCityId Town, EBuilding Building) = 0;  // false when another one needs it
    virtual void SetEnchantment(FCityId Town, ECityEnchantment Enchantment, FWizardId Wizard) = 0;      // no wizard: ends it
    virtual void SetNightshadeCount(FCityId Town, int Count) = 0;
    virtual void SetPopulation(FCityId Town, int Population, int Growth) = 0;
    virtual void AddKnownBy(FCityId Town, FWizardId Wizard) = 0;

    // The parts of a turn, in the order of the original
    virtual void GrowOutposts(const FTownInput & Input) = 0;
    // Population and products of each town, one after the other. Removes no unit: only World knows whether there is room nearby.
    virtual void Grow(const FTownInput & Input, const FTownTurnCalls & Calls) = 0;
    virtual void Update(FCityId Town, const FTownInput & Input) = 0;    // FTown::Output
    // At the end of the turn: what they had replaced stands again. Queues stay as they are: after ProductImpossible the person is told first,
    // and whoever tells him calls DropImpossibleProducts().
    virtual void ForgetRemovedBuildings() = 0;
    virtual void AllowSelling(FWizardId Wizard) = 0;                    // his towns may sell a building again

    // Towns whose product is FProduct::EKind::Undecided
    virtual std::vector<FCityId> GetUndecided(FWizardId Wizard) const = 0;
    // Person when nothing was set. Independent towns are always led by Computer.
    virtual void SetLeader(FWizardId Wizard, ETownLeader Leader) = 0;
    virtual ETownLeader GetLeader(FWizardId Wizard) const = 0;

    virtual void SetBonus(FWizardId Wizard, const FTownBonus & Bonus) = 0;

    // Only for the old code: everything after loading or starting a game, and one town whose data was written directly.
    virtual void TakeOver(std::vector<FTown> Towns, std::vector<FCapital> Capitals) = 0;
    virtual void Overwrite(const FTown & Town) = 0;
    // Without what Found() and Destroy() do besides. The ID is new, whatever the town has.
    virtual FCityId Adopt(const FTown & Town) = 0;
    virtual void Forget(FCityId Town) = 0;

    virtual void Serialize(FArchive & Archive) = 0;
};

// The tables must live as long as the result.
std::unique_ptr<ITowns> CreateTowns(const FTownTables & Tables, const FUnitTypeTable & UnitTypes, const FGameSettings & Settings, IWizards & Wizards,
    IUnits & Units, IRandom & Random, FIdGenerator & Ids, FGameEvents & Events);

#endif // TOWNS_I_TOWNS_H
