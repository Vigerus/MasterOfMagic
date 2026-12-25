#ifndef BATTLE_BATTLE_SUBSYSTEM_H
#define BATTLE_BATTLE_SUBSYSTEM_H

#include <functional>
#include <memory>
#include <vector>

#include "Battle.h"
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
    // The tables and the generator must live longer. OldFight: the game still fights all its battles with the old code.
    UBattleSubsystem(const FUnitTypeTable & InUnitTypes, const FSpellTable & InSpells, IRandom & InRandom, FMonsterFight InOldFight);

    UBattle & Start(const FBattleSetup & Setup);
    void End(const UBattle & Battle);                       // it is gone afterwards

    // The units of the wizard on the square attack monsters that are no units of the map. What happens to the wizard's units is applied.
    FMonsterBattleResult FightMonsters(FWizardId Wizard, FMapPosition Position, const std::vector<FMonsterGroup> & Monsters);

private:
    const FUnitTypeTable & UnitTypes;
    const FSpellTable & Spells;
    IRandom & Random;
    std::vector<std::unique_ptr<UBattle>> Battles;
    FMonsterFight OldFight;
};

#endif // BATTLE_BATTLE_SUBSYSTEM_H
