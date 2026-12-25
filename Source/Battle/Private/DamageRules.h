#ifndef BATTLE_DAMAGE_RULES_H
#define BATTLE_DAMAGE_RULES_H

#include <cstddef>
#include <cstdint>

#include "BattleTables.h"
#include "Spells.h"

class IRandom;

// What an attack is made of, for the defense
struct FAttackKind
{
    int Type = rat_NONE;                // rat_, rat_NONE for melee
    int Realm = -1;                     // sbr_, or -1
    uint32_t Immunities = 0;            // USA_, those that help against it
    uint32_t Attributes = 0;            // Att_
};

namespace DamageRules
{

int GetResistance(const FBattleUnit & Unit, int Realm);                                     // Realm: sbr_, or -1
int RollResistance(const FBattleUnit & Unit, int Modifier, int Realm, IRandom & Random);    // 0: resisted, otherwise by how much it failed
int GetDefense(const FBattleUnit & Unit, const FAttackKind & Attack);                       // without walls

// Strength 0: that of the spell. The damage is normal damage.
int RollSpell(const FBattleUnit & Unit, ESpell Spell, int Strength, const FBattleTables & Tables, IRandom & Random);
void Apply(FBattleUnit & Unit, const FDamage & Damage);                                     // it may die
void Heal(FBattleState & State, size_t Unit, int Amount, bool bIsStolenLife, const FBattleTables & Tables);

} // namespace DamageRules

#endif // BATTLE_DAMAGE_RULES_H
