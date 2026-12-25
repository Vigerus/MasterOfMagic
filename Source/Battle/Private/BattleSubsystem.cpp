#include "BattleSubsystem.h"

#include <cassert>
#include <utility>

UBattleSubsystem::UBattleSubsystem(FMonsterFight InOldFight)
    : OldFight(std::move(InOldFight))
{
}


FMonsterBattleResult UBattleSubsystem::FightMonsters(FWizardId Wizard, FMapPosition Position, const std::vector<FMonsterGroup> & Monsters)
{
    assert(OldFight && "battles need the old code");
    return OldFight ? OldFight(Wizard, Position, Monsters) : FMonsterBattleResult();
}
