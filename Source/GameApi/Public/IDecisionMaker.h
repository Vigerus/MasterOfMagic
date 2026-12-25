#ifndef GAMEAPI_I_DECISION_MAKER_H
#define GAMEAPI_I_DECISION_MAKER_H

#include <optional>
#include <string>

#include "GameIds.h"
#include "ItemData.h"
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

struct FItemOffer
{
    FItem Item;
    int Cost = 0;                                   // gold
};

struct FMercenaryOffer
{
    EUnitType Type = EUnitType::HeroDwarf;
    int Count = 0;
    int Level = 0;                                  // UL_
    int Cost = 0;                                   // for all together

    bool operator==(const FMercenaryOffer &) const = default;
};

struct FHeroOffer
{
    EUnitType Hero = EUnitType::HeroDwarf;
    int Cost = 0;                                   // gold
};

struct FHeroNameQuestion
{
    EUnitType Hero = EUnitType::HeroDwarf;
    std::string Name;                               // what he is called so far
};

// Every question the rules can ask a player. The rules wait for the answer. Who answers (a person, an AI) they do not know.
class IDecisionMaker
{
public:
    virtual ~IDecisionMaker() = default;

    // "You have found a cave. Scouts have spotted ... Do you wish to enter?" Without a guard it is only shown, and the answer does not matter.
    virtual bool EnterLair(const FLairQuestion & Question) = 0;

    // A hero was a prisoner in a lair and wants to join.
    virtual bool AcceptPrisoner(const FPrisonerQuestion & Question) = 0;

    // Offers at the end of a turn. The wizard has enough gold, and pays after a yes.
    virtual bool BuyItem(const FItemOffer & Offer) = 0;
    virtual bool HireMercenaries(const FMercenaryOffer & Offer) = 0;
    virtual bool HireHero(const FHeroOffer & Offer) = 0;

    // Always right after a hero has joined.
    virtual std::string NameHero(const FHeroNameQuestion & Question) = 0;
};

#endif // GAMEAPI_I_DECISION_MAKER_H
