#ifndef UNITS_HERO_ROSTER_H
#define UNITS_HERO_ROSTER_H

#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "Archive.h"
#include "GameIds.h"
#include "Spells.h"
#include "UnitTypes.h"

struct FHero
{
    EUnitType Type = EUnitType::HeroDwarf;
    std::string Name;
    uint32_t Abilities = 0;                     // HSA_
    int CastingSkill = 0;
    std::array<ESpell, 4> Spells = {};

    FUnitId Unit;                               // in service: position, level, experience and damage are there

    // Out of service: what he comes back with
    int Level = 0;
    int Experience = 0;

    bool operator==(const FHero &) const = default;

    void Serialize(FArchive & Archive);
};

// The heroes of one wizard. There is one of each type, with abilities of his own. Who is in none of the lists is lost for good.
class FHeroRoster
{
public:
    FHeroRoster() = default;
    explicit FHeroRoster(std::vector<FHero> InCandidates, std::vector<FHero> InHeroes = {}, std::vector<FHero> InDead = {});

    std::span<const FHero> GetHeroes() const { return Heroes; }             // in service
    std::span<const FHero> GetCandidates() const { return Candidates; }     // may offer to join
    std::span<const FHero> GetDead() const { return Dead; }                 // Resurrection can bring them back, in the order of their types

    // In any of the lists. None when he is lost.
    const FHero * Find(EUnitType Type) const;

    void Hire(EUnitType Type, FUnitId Unit);
    void Resurrect(EUnitType Type, FUnitId Unit);
    void Dismiss(EUnitType Type, const std::string & Name, int Level, int Experience);      // he may offer himself again
    void Kill(EUnitType Type, const std::string & Name, int Level, int Experience);
    void Lose(EUnitType Type);

    bool operator==(const FHeroRoster &) const = default;

    void Serialize(FArchive & Archive);

private:
    bool IsValid() const;

    std::vector<FHero> Heroes;
    std::vector<FHero> Candidates;
    std::vector<FHero> Dead;
};

#endif // UNITS_HERO_ROSTER_H
