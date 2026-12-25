#ifndef BATTLE_BATTLE_ATTACK_H
#define BATTLE_BATTLE_ATTACK_H

#include "BattleState.h"

struct FAttackResult
{
    FDamage Defender;
    FDamage Attacker;                   // when the other one strikes back

    bool operator==(const FAttackResult &) const = default;
};

struct FAttackOutcome
{
    bool bWasShot = false;
    FAttackResult Damage;               // without what the attacker takes from a Wall of Fire on the way
    bool bBrokeWall = false;
};

#endif // BATTLE_BATTLE_ATTACK_H
