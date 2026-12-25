#ifndef BATTLE_BATTLE_SUBSYSTEM_H
#define BATTLE_BATTLE_SUBSYSTEM_H

#include <functional>
#include <vector>

#include "GameIds.h"
#include "MapPosition.h"
#include "UnitTypes.h"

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

using FMonsterFight = std::function<FMonsterBattleResult(FWizardId Wizard, FMapPosition Position, const std::vector<FMonsterGroup> & Monsters)>;

class UBattleSubsystem
{
public:
    // The battles are still fought by the old code.
    explicit UBattleSubsystem(FMonsterFight InOldFight);

    // The units of the wizard on the square attack monsters that are no units of the map. What happens to the wizard's units is applied.
    FMonsterBattleResult FightMonsters(FWizardId Wizard, FMapPosition Position, const std::vector<FMonsterGroup> & Monsters);

private:
    FMonsterFight OldFight;
};

#endif // BATTLE_BATTLE_SUBSYSTEM_H
