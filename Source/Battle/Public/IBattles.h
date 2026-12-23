// Provisional: only what World needs so far. FBattleSetup and FBattleResult come with step 10.

#ifndef BATTLE_I_BATTLES_H
#define BATTLE_I_BATTLES_H

#include <memory>
#include <vector>

#include "GameIds.h"
#include "MapPosition.h"
#include "UnitTypes.h"

class IRandom;
class IUnits;
class IWizards;

struct FMonsterGroup
{
    EUnitType Type = EUnitType::HeroDwarf;
    int Count = 0;

    bool operator==(const FMonsterGroup &) const = default;
};

struct FMonsterBattleResult
{
    bool bWizardWon = false;
    std::vector<EUnitType> Survivors;       // of the monsters, when they won. Also units they raised or took over.
};

class IBattles
{
public:
    virtual ~IBattles() = default;

    // The units of the wizard on the square attack monsters that are no units of the map. What happens to the wizard's units is applied.
    virtual FMonsterBattleResult FightMonsters(FWizardId Wizard, FMapPosition Position, const std::vector<FMonsterGroup> & Monsters) = 0;
};

std::unique_ptr<IBattles> CreateBattles(IWizards & Wizards, IUnits & Units, IRandom & Random);

#endif // BATTLE_I_BATTLES_H
