#include "BattleSubsystem.h"

#include <cassert>
#include <utility>

UBattleSubsystem::UBattleSubsystem(const FUnitTypeTable & InUnitTypes, const FSpellTable & InSpells, IRandom & InRandom, FMonsterFight InOldFight)
    : UnitTypes(InUnitTypes)
    , Spells(InSpells)
    , Random(InRandom)
    , OldFight(std::move(InOldFight))
{
}


UBattle & UBattleSubsystem::Start(const FBattleSetup & Setup)
{
    return *Battles.emplace_back(std::make_unique<UBattle>(Setup, UnitTypes, Spells, Random));
}


void UBattleSubsystem::End(const UBattle & Battle)
{
    std::erase_if(Battles, [&Battle](const std::unique_ptr<UBattle> & Candidate) { return Candidate.get() == &Battle; });
}


FMonsterBattleResult UBattleSubsystem::FightMonsters(FWizardId Wizard, FMapPosition Position, const std::vector<FMonsterGroup> & Monsters)
{
    assert(OldFight && "battles need the old code");
    return OldFight ? OldFight(Wizard, Position, Monsters) : FMonsterBattleResult();
}
