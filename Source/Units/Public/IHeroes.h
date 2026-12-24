#ifndef UNITS_I_HEROES_H
#define UNITS_I_HEROES_H

#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "GameIds.h"
#include "Spells.h"
#include "StaticData.h"
#include "UnitTypes.h"

class IRandom;
class IWizards;

enum class EHeroState
{
    Free,           // may offer to join
    Dead,           // can be brought back with Resurrection
    Gone,           // is or was in service and does not come again by itself

    Count
};

// Every wizard has heroes of his own, one of each type, with different abilities. They are rolled at the start of a game.
struct FHero
{
    EHeroState State = EHeroState::Free;
    int Level = 0;                              // to start with, or when he left
    uint32_t Abilities = 0;                     // HSA_
    int CastingSkill = 0;
    std::array<ESpell, 4> Spells = {};

    std::string Name;
    int Experience = 0;                         // of one who left, for Resurrection

    bool operator==(const FHero &) const = default;

    void Serialize(FArchive & Archive);
};

// The heroes a wizard can get. One in service is also a unit, see IUnits.
class IHeroes
{
public:
    virtual ~IHeroes() = default;

    // For a new game: rolls abilities and spells of all heroes of every wizard.
    virtual void Roll() = 0;

    virtual const FHero & Get(FWizardId Wizard, EUnitType Type) const = 0;
    virtual void Set(FWizardId Wizard, EUnitType Type, const FHero & Hero) = 0;

    // Nobody has heroes any more, for another game
    virtual void Clear() = 0;

    // Those who are dead and can be brought back, in the order of their types
    virtual std::vector<EUnitType> GetDead(FWizardId Wizard) const = 0;

    enum class EClass
    {
        Any,
        Hero,
        Champion
    };

    // A free hero who would join. Fame decides who comes, except for one who is free of charge.
    virtual std::optional<EUnitType> PickRandom(FWizardId Wizard, EClass Class, bool bIsFree, int Fame) = 0;

    virtual void Serialize(FArchive & Archive) = 0;
};

// The slots for items of a hero, ist_
std::array<int, NUM_HERO_ITEM_SLOTS> GetItemSlots(int HeroType);

// The tables must live as long as the result.
std::unique_ptr<IHeroes> CreateHeroes(const FUnitTypeTable & UnitTypes, const FHeroTypeTable & HeroTypes, const IWizards & Wizards, IRandom & Random);

#endif // UNITS_I_HEROES_H
