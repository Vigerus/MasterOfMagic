#ifndef BATTLE_ATTACK_ROLL_H
#define BATTLE_ATTACK_ROLL_H

#include <cstddef>

#include "BattleAttack.h"
#include "BattleTables.h"

class IRandom;
struct FStrike;

// Everything that happens when one unit attacks another, in the order of the original
class UAttackRoll
{
public:
    UAttackRoll(const FBattleTables & InTables, IRandom & InRandom, FBattleState & InState, size_t InAttacker, size_t InDefender);

    FAttackResult Shoot();
    FAttackResult Strike();     // with everything that comes before and after a melee attack

private:
    bool PaysForSecondShot();
    void RollShot();

    void RollThrowsAndBreath();
    void RollGazeBack();
    void RollMelee();
    void RollFirstStrike();
    void RollStrikeBack();
    void RollNormalStrike();
    void RollStrike();

    int RollFear();
    int CountDefendersLeft() const;
    FDamage Roll(const FStrike & Order);

    const FBattleTables & Tables;
    IRandom & Random;
    FBattleState & State;
    const size_t AttackerIndex;
    const size_t DefenderIndex;
    FBattleUnit & Attacker;
    FBattleUnit & Defender;

    FAttackResult Result;
    int GazeDamage = 0;         // to the attacker
    int MissingFigures = 0;     // of the attacker, that do not strike
};

#endif // BATTLE_ATTACK_ROLL_H
