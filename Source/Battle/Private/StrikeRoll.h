#ifndef BATTLE_STRIKE_ROLL_H
#define BATTLE_STRIKE_ROLL_H

#include <cstddef>

#include "BattleTables.h"
#include "DamageRules.h"

class IRandom;

enum class EStrikeKind
{
    Melee,
    ThrownOrBreath,             // or a gaze: comes before melee
    Shot
};

// One attack with all figures of a unit
struct FStrike
{
    size_t Striker = 0;
    size_t Target = 0;
    int Figures = 0;            // that take part. Can be 0 or less.
    EStrikeKind Kind = EStrikeKind::Melee;
    bool bIsStrikingBack = false;
};

class UStrikeRoll
{
public:
    UStrikeRoll(const FBattleTables & InTables, IRandom & InRandom, FBattleState & InState, const FStrike & InStrike);

    // The damage to the target, which is not applied. A striker that steals life gets it at once.
    FDamage Run();

private:
    void AddMelee();
    void AddRanged();
    int GetDistancePenalty() const;
    uint32_t GetHelpfulImmunities() const;
    int GetWallDefense() const;
    bool CanReach() const;
    bool IsTargetBlurred() const;

    FDamage RollImmolationAndGazes();
    FDamage RollTouches();
    void RollLifeStealing(FDamage & Damage);
    int RollPoison();
    int RollMainDamage();
    int RollBlur(int Hits);
    int RollBlocked();
    int RollRest();
    int SpreadOverFigures(int MainDamage, int SpecialDamage);

    bool FailsToResist(int Modifier, int Realm);
    int CountFiguresThatFail(int Modifier, int Realm);
    void AddMainDamage(FDamage & Damage, int Amount) const;

    const FBattleTables & Tables;
    IRandom & Random;
    FBattleState & State;
    const FStrike Strike;
    const FBattleUnit & Striker;
    const FBattleUnit & Target;

    // Read once, although the striker may change when it steals life
    FAttackKind Attack;
    uint32_t AddedAttributes = 0;       // Att_, those from items and enchantments
    int Strength = 0;
    int ToHit = 0;
    int ToBlock = 0;
    int SpecialPenalty = 0;             // to the resistance against gazes and touches

    int AlwaysBlocked = 0;
    int TargetHits = 1;
    int FrontDamage = 0;                // of the target
    int Defense = 0;
    bool bIsImmuneToMagic = false;
    bool bIgnoresDefense = false;
    bool bCreatesUndead = false;
};

#endif // BATTLE_STRIKE_ROLL_H
