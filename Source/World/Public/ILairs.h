#ifndef WORLD_I_LAIRS_H
#define WORLD_I_LAIRS_H

#include <array>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

#include "GameEvents.h"
#include "GameIds.h"
#include "GameSettings.h"
#include "LairTypes.h"
#include "MapPosition.h"
#include "NodeTypes.h"
#include "StaticData.h"
#include "UnitTypes.h"

class UBattleSubsystem;
class IItems;
class IPlayerDecisions;
class IRandom;
class ISpells;
class IUnits;
class IWizards;

struct FLairGuards
{
    EUnitType Type = EUnitType::HeroDwarf;      // means nothing when both counts are 0
    int Count = 0;                              // alive now
    int InitialCount = 0;

    bool operator==(const FLairGuards &) const = default;

    void Serialize(FArchive & Archive) { Archive << Type << Count << InitialCount; }
};

struct FLair
{
    FLairId Id;
    ELairType Type = ELairType::None;
    FMapPosition Position;
    bool bIsIntact = false;             // false: cleared, or never used

    std::array<FLairGuards, 2> Guards;

    int Gold = 0;
    int Mana = 0;
    int SpellRarity = 0;                // 1 common to 4 very rare, 0 none
    int SpecialCount = 0;               // points for books and retorts, 0 to 2. Never together with SpellRarity.
    bool bHasPrisoner = false;
    std::vector<int> ItemValues;        // 0 to 3 items

    std::vector<FWizardId> FoundBy;     // wizards that know the first kind of guards
    std::vector<FWizardId> FoughtBy;    // wizards that know both kinds

    bool operator==(const FLair &) const = default;

    void Serialize(FArchive & Archive);
};

enum class ELairResult
{
    Declined,       // the player did not want to enter
    Lost,           // the guards won
    Won             // the lair is cleared. The reward is in the event FLairCleared.
};

// For Generate(). Towers must already be on the map, they are guarded on both planes.
struct FLairSites
{
    struct FNodeSite
    {
        FMapPosition Position;
        ENodeType Type = ENodeType::Sorcery;
        int Power = 0;
    };

    std::vector<FMapSquare> Towers;
    std::vector<FNodeSite> Nodes;
    std::function<bool(FMapPosition)> IsOcean;
};

class ILairs
{
public:
    virtual ~ILairs() = default;

    // Fills the map of a new game.
    virtual void Generate(const FLairSites & Sites, const FGameSettings & Settings) = 0;

    // Only intact lairs. Towers and nodes are lairs, too, as long as they are guarded.
    virtual std::optional<FLairId> FindAt(FMapPosition Position) const = 0;
    virtual std::optional<FLair> Find(FLairId Lair) const = 0;

    // All entries, also the cleared ones. Order and number are those of the original, because random picks depend on them.
    virtual std::vector<FLair> GetAll() const = 0;

    // The units of the wizard are on the square. Asks, fights and gives the reward.
    virtual ELairResult Enter(FLairId Lair, FWizardId Wizard, IPlayerDecisions & Decisions) = 0;

    // A town was destroyed by monsters, who stay there. Guards: at most two kinds, the more expensive one first.
    // None when there is no entry left for another lair, so ask HasRoomForRuins() before.
    virtual bool HasRoomForRuins() const = 0;
    virtual std::optional<FLairId> AddRuins(FMapPosition Position, const std::vector<FLairGuards> & Guards, int Gold) = 0;

    // Only for the old code, which loads and starts games: replaces all lairs.
    virtual void TakeOver(std::vector<FLair> Lairs) = 0;

    virtual void Serialize(FArchive & Archive) = 0;
};

// Lairs: to start with, for games of the old code and for tests. A new game calls Generate().
std::unique_ptr<ILairs> CreateLairs(const FUnitTypeTable & UnitTypes, IWizards & Wizards, IUnits & Units, IItems & Items, ISpells & Spells,
    UBattleSubsystem & Battles, IRandom & Random, FIdGenerator & Ids, FGameEvents & Events, std::vector<FLair> Lairs = {});

#endif // WORLD_I_LAIRS_H
