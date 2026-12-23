#ifndef GAMEAPI_PLAYER_DECISIONS_H
#define GAMEAPI_PLAYER_DECISIONS_H

#include <optional>

#include "GameIds.h"
#include "LairTypes.h"
#include "MapPosition.h"
#include "UnitTypes.h"

struct FLairQuestion
{
    FLairId Lair;
    ELairType Type = ELairType::None;
    FMapPosition Position;
    std::optional<EUnitType> Guard;     // the first kind of guards, which the scouts see. Nothing: the lair is empty.
};

struct FPrisonerQuestion
{
    EUnitType Hero = EUnitType::HeroDwarf;
    FMapPosition Position;
};

// Every question the rules can ask a player. The rules wait for the answer. Who answers (a person, an AI) they do not know.
class IPlayerDecisions
{
public:
    virtual ~IPlayerDecisions() = default;

    // "You have found a cave. Scouts have spotted ... Do you wish to enter?" Without a guard it is only shown, and the answer does not matter.
    virtual bool EnterLair(const FLairQuestion & Question) = 0;

    // A hero was a prisoner in a lair and wants to join.
    virtual bool AcceptPrisoner(const FPrisonerQuestion & Question) = 0;
};

#endif // GAMEAPI_PLAYER_DECISIONS_H
