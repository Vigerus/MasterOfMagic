#ifndef BATTLE_BATTLE_RULES_H
#define BATTLE_BATTLE_RULES_H

#include "IBattleRules.h"

// Skeleton: compiles, does nothing.
class FBattleRules final : public IBattleRules
{
public:
    FBattleUnit MakeUnit(const FBattleUnitSource & Source, const FBattleWorld & World) const override;
    void UpdateSides(FBattleState & State) const override;
    void UpdateValues(FBattleState & State, size_t Unit) const override;
    int GetMoves(const FBattleState & State, size_t Unit) const override;

    int GetResistance(const FBattleUnit & Unit, int Realm) const override;
    int RollResistance(const FBattleUnit & Unit, int Modifier, int Realm) override;
    int GetDefense(const FBattleUnit & Unit, const FAttackKind & Attack) const override;

    int RollSpellDamage(const FBattleUnit & Unit, ESpell Spell, int Strength) override;
    void ApplyDamage(FBattleUnit & Unit, const FDamage & Damage) const override;
    void Heal(FBattleState & State, size_t Unit, int Amount, bool bIsStolenLife) const override;

    EShotObstacle GetShotObstacle(const FBattleState & State, size_t Attacker, size_t Defender) const override;
    std::optional<bool> ChoosesToShoot(const FBattleState & State, size_t Attacker, size_t Defender) const override;
    FAttackResult RollAttack(FBattleState & State, size_t Attacker, size_t Defender, bool bShoots) override;
    void PayForAttack(FBattleState & State, size_t Attacker, bool bShoots) const override;
    bool RollWallDamage(FBattleState & State, size_t Attacker, FBattleSquare Square) override;

    void Attack(FBattleState & State, size_t Attacker, size_t Defender) override;
    void AttackWall(FBattleState & State, size_t Attacker, FBattleSquare Square) override;
};

#endif // BATTLE_BATTLE_RULES_H
