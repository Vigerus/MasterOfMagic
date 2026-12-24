#ifndef WORLD_LAIR_GENERATOR_H
#define WORLD_LAIR_GENERATOR_H

#include <optional>
#include <vector>

#include "ILairs.h"
#include "Races.h"

// Makes the lairs of a new game, with guards and treasure. They have no IDs yet.
class FLairGenerator
{
public:
    FLairGenerator(const FUnitTypeTable & InUnitTypes, const FGameSettings & InSettings, IRandom & InRandom);

    std::vector<FLair> Generate(const FLairSites & Sites);

private:
    enum class EStrength
    {
        Strong,
        Weak
    };

    FLair MakeTower(FMapSquare Square);
    FLair MakeNode(const FLairSites::FNodeSite & Node);
    void AddScatteredLairs(std::vector<FLair> & Lairs, const FLairSites & Sites, EStrength Strength, int Count);
    FMapPosition RollFreePosition(const std::vector<FLair> & Lairs, const FLairSites & Sites);
    int RollBudget(EStrength Strength, EPlane Plane);
    ELairType RollScatteredType();

    // The budget decides how strong the guards are, and they decide how much treasure there is.
    FLair MakeLair(ELairType Type, FMapPosition Position, int Budget);

    void AddGuards(FLair & Lair, int Budget);
    ERace RollGuardRace(ELairType Type);
    std::optional<EUnitType> RollGuardType(ERace Race, int Budget, int MaxDivisor, std::optional<EUnitType> Excluded);
    std::optional<EUnitType> FindMostExpensive(ERace Race, int CostLimit, std::optional<EUnitType> Excluded) const;

    void AddTreasure(FLair & Lair);
    int RollTreasureBudget(const FLair & Lair);
    int GetCost(EUnitType Type) const;
    int GetCost(const FLairGuards & Guards) const;

    // Each adds one kind of treasure if the budget allows it, and returns what it costs.
    int RollGold(FLair & Lair, int Budget);
    int RollMana(FLair & Lair, int Budget);
    int RollItem(FLair & Lair, int Budget);
    int AddPrisoner(FLair & Lair, int Budget) const;
    int RollSpell(FLair & Lair, int Budget);
    int RollSpecials(FLair & Lair, int Budget);
    int RollCoins(int Budget);

    const FUnitTypeTable & UnitTypes;
    const FGameSettings Settings;
    IRandom & Random;
};

#endif // WORLD_LAIR_GENERATOR_H
