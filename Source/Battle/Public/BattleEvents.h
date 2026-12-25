#ifndef BATTLE_BATTLE_EVENTS_H
#define BATTLE_BATTLE_EVENTS_H

#include <variant>
#include <vector>

#include "BattleAttack.h"
#include "BattleSquare.h"
#include "BattleState.h"
#include "Spells.h"

// What the screen shows, in this order. The units are as they were after it.

struct FUnitAttacked
{
    FAttackOutcome Outcome;
    FBattleUnit Attacker;
    FBattleUnit Defender;
};

struct FWallAttacked
{
    FBattleUnit Attacker;
    FBattleSquare Square;
    bool bBroke = false;
};

struct FUnitMoved
{
    FBattleUnit Unit;
    std::vector<FBattleSquare> Path;    // without the start
    FDamage FireDamage;                 // from a Wall of Fire on the way
    bool bTeleported = false;
};

struct FUnitHitBySpell
{
    ESpell Spell = ESpell::None;
    FDamage Damage;
    FBattleUnit Unit;
};

// After the enchantments that hit at its start
struct FRoundStarted
{
    int Round = 0;
    std::vector<FBattleUnit> Units;
};

struct FTurnStarted
{
    EBattleSide Side = EBattleSide::Defender;
};

enum class EBattleEnd
{
    Destroyed,
    Fled,
    TooManyRounds
};

struct FBattleResult
{
    EBattleSide Winner = EBattleSide::Defender;
    EBattleEnd Reason = EBattleEnd::Destroyed;

    bool operator==(const FBattleResult &) const = default;
};

using FBattleEvent = std::variant<FUnitAttacked, FWallAttacked, FUnitMoved, FUnitHitBySpell, FRoundStarted, FTurnStarted, FBattleResult>;

#endif // BATTLE_BATTLE_EVENTS_H
