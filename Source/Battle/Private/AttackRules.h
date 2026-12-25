#ifndef BATTLE_ATTACK_RULES_H
#define BATTLE_ATTACK_RULES_H

#include <cstddef>
#include <optional>

#include "BattleAttack.h"
#include "BattleTables.h"

class IRandom;

// Why a unit can not shoot at another
enum class EShotObstacle
{
    None,
    Invisible,
    WallOfDarkness
};

// Units are given by their index in FBattleState::Units.
namespace AttackRules
{

EShotObstacle GetShotObstacle(const FBattleState & State, size_t Attacker, size_t Defender);
// Nothing when it can neither shoot nor strike from where it is
std::optional<bool> ChoosesToShoot(const FBattleState & State, size_t Attacker, size_t Defender);

// All of an attack. Nothing when it is not possible.
std::optional<FAttackOutcome> Attack(FBattleState & State, size_t Attacker, size_t Defender, const FBattleTables & Tables, IRandom & Random);
bool CanAttackWall(const FBattleState & State, size_t Attacker, FBattleSquare Square);
bool AttackWall(FBattleState & State, size_t Attacker, FBattleSquare Square, const FBattleTables & Tables, IRandom & Random);      // whether it broke

// The steps of Attack()

// The damage is not applied. But the attacker may get life, lose mana or ammo to a second shot, and die in a Wall of Fire.
FAttackResult Roll(FBattleState & State, size_t Attacker, size_t Defender, bool bShoots, const FBattleTables & Tables, IRandom & Random);
// Moves, and mana or ammo
void Pay(FBattleState & State, size_t Attacker, bool bShoots, const FBattleTables & Tables);
// The wall may break when the attacker crushes walls. Also after an attack on a unit behind it.
bool RollWallDamage(FBattleState & State, size_t Attacker, FBattleSquare Square, IRandom & Random);

} // namespace AttackRules

#endif // BATTLE_ATTACK_RULES_H
