#ifndef TOWNS_TOWN_FACTS_H
#define TOWNS_TOWN_FACTS_H

#include "ITowns.h"
#include "TownLand.h"

// What the calculations need besides the town itself. See FTownSubsystem::GetFacts().
struct FTownFacts
{
    const FTownTables & Tables;
    FTownLand Land;
    int TradePercent = 0;               // more gold, because of water and roads

    // The owner. Everything stays like this for an independent town.
    ERace RulingRace = ERace::Barbarian;
    int TaxRate = 0;
    int BookCount = 0;
    bool bHasLifeBooks = false;
    bool bHasDeathBooks = false;
    bool bHasHolyOrUnholyPower = false; // Divine Power or Infernal Power
    bool bHasJustCause = false;
    bool bIsCapital = false;

    bool bIsWasted = false;             // by the Great Wasting of another wizard
    bool bIsBurned = false;             // by the Armageddon of another wizard
    int GarrisonCount = 0;              // units that can keep the people quiet

    // Events
    bool bIsManaShort = false;
    bool bIsGoodMoon = false;
    bool bIsBadMoon = false;
    bool bIsBooming = false;

    int Difficulty = 0;
    FTownBonus Bonus = {};
};

#endif // TOWNS_TOWN_FACTS_H
