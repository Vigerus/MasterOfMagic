#ifndef GAMEAPI_GAME_EVENTS_H
#define GAMEAPI_GAME_EVENTS_H

#include <optional>
#include <string>
#include <variant>
#include <vector>

#include "Delegate.h"
#include "GameIds.h"
#include "LairTypes.h"
#include "MapPosition.h"
#include "MagePerks.h"
#include "SpellDefs.h"
#include "Spells.h"
#include "TownData.h"
#include "UnitTypes.h"

// A spell book or a perk
struct FSpecialReward
{
    int BookRealm = sbr_NONE;
    EMagePerk Perk = EMagePerk::None;

    bool operator==(const FSpecialReward &) const = default;
};

struct FLairReward
{
    int Gold = 0;
    int Mana = 0;
    std::vector<FItemId> Items;
    std::optional<ESpell> Spell;
    std::vector<FSpecialReward> Specials;
    std::optional<EUnitType> Prisoner;
    int PartCount = 0;      // as counted by the original (a book counts twice), which decides about ", " and " and " in the message

    bool operator==(const FLairReward &) const = default;
};

// A wizard was asked about a lair, so from now on knows what guards it.
struct FLairFound
{
    FWizardId Wizard;
    FLairId Lair;
    ELairType Type = ELairType::None;
    FMapPosition Position;
};

struct FLairCleared
{
    FWizardId Wizard;
    FLairId Lair;
    ELairType Type = ELairType::None;
    FMapPosition Position;
    FLairReward Reward;
};

// The wizard gets these items now, for the vault or a hero. Sent when a hero who joined at the same time can take one.
struct FItemsFound
{
    FWizardId Wizard;
    FMapPosition Position;
    std::vector<FItemId> Items;
};

// The new level counts from now on.
struct FHeroReachedLevel
{
    FWizardId Wizard;
    FUnitId Hero;
    int Level = 0;
};

// What happened in a town, for the messages at the start of the turn
struct FTownReport
{
    enum class EKind
    {
        Grew,
        Shrank,
        BecameTown,         // was an outpost
        Deserted,           // an outpost without people. The town is gone.
        ProductFinished,
        ProductImpossible,  // a building it needs was lost
        TooManyUnits        // the unit is lost, and so is the work
    };

    EKind Kind = EKind::Grew;
    FWizardId Owner;
    FCityId Town;
    std::string Name;
    FProduct Product;       // of the last three
};

// Everything the rules can tell, with all that is needed to show it. New kinds are added at the end.
using FGameEvent = std::variant<FLairFound, FLairCleared, FHeroReachedLevel, FItemsFound, FTownReport>;

// One stream for all rules modules, so the order is kept. The session passes on to each player what that player may see.
using FGameEvents = TDelegate<const FGameEvent &>;

#endif // GAMEAPI_GAME_EVENTS_H
