#ifndef BATTLE_I_BATTLE_RULES_H
#define BATTLE_I_BATTLE_RULES_H

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>

#include "BattleState.h"
#include "Spells.h"
#include "StaticData.h"

class IRandom;

// Why a unit can not shoot at another
enum class EShotObstacle
{
    None,
    Invisible,
    WallOfDarkness
};

// What an attack is made of, for the defense
struct FAttackKind
{
    int Type = rat_NONE;                // rat_, rat_NONE for melee
    int Realm = -1;                     // sbr_, or -1
    uint32_t Immunities = 0;            // USA_, those that help against it
    uint32_t Attributes = 0;            // Att_
};

struct FAttackResult
{
    FDamage Defender;
    FDamage Attacker;                   // when the other one strikes back

    bool operator==(const FAttackResult &) const = default;
};

// The rules of a battle: calculates, and changes only what it is given. It keeps nothing.
// Units are given by their index in FBattleState::Units.
class IBattleRules
{
public:
    virtual ~IBattleRules() = default;

    // Values

    // A unit as it is without a battle: also for its window, for prices of mercenaries, and for spells on the map
    virtual FBattleUnit MakeUnit(const FBattleUnitSource & Source, const FBattleWorld & World) const = 0;
    // The Leadership and so on of both sides, and light and darkness of the town and the world. At the start of the battle and of every turn, before UpdateValues().
    virtual void UpdateSides(FBattleState & State) const = 0;
    // After everything that changes a unit. Not the moves left.
    virtual void UpdateValues(FBattleState & State, size_t Unit) const = 0;
    virtual int GetMoves(const FBattleState & State, size_t Unit) const = 0;                    // per turn, in half points

    virtual int GetResistance(const FBattleUnit & Unit, int Realm) const = 0;                   // Realm: sbr_, or -1
    virtual int RollResistance(const FBattleUnit & Unit, int Modifier, int Realm) = 0;          // 0: resisted, otherwise by how much it failed
    virtual int GetDefense(const FBattleUnit & Unit, const FAttackKind & Attack) const = 0;     // without walls

    // Damage

    virtual int RollSpellDamage(const FBattleUnit & Unit, ESpell Spell, int Strength = 0) = 0;  // Strength 0: that of the spell. The damage is normal damage.
    virtual void ApplyDamage(FBattleUnit & Unit, const FDamage & Damage) const = 0;             // it may die
    virtual void Heal(FBattleState & State, size_t Unit, int Amount, bool bIsStolenLife) const = 0;

    // Attacks. Attack() does all of it. A battle that is drawn does the steps one by one, with the pictures in between.

    virtual EShotObstacle GetShotObstacle(const FBattleState & State, size_t Attacker, size_t Defender) const = 0;
    // Nothing when it can neither shoot nor strike from where it is
    virtual std::optional<bool> ChoosesToShoot(const FBattleState & State, size_t Attacker, size_t Defender) const = 0;
    // The damage is not applied. But the attacker may get life, lose mana or ammo to a second shot, and die in a Wall of Fire.
    virtual FAttackResult RollAttack(FBattleState & State, size_t Attacker, size_t Defender, bool bShoots) = 0;
    // Moves, and mana or ammo
    virtual void PayForAttack(FBattleState & State, size_t Attacker, bool bShoots) const = 0;
    // The wall may break when the attacker crushes walls. Also after an attack on a unit behind it.
    virtual bool RollWallDamage(FBattleState & State, size_t Attacker, FBattleSquare Square) = 0;

    virtual void Attack(FBattleState & State, size_t Attacker, size_t Defender) = 0;
    virtual void AttackWall(FBattleState & State, size_t Attacker, FBattleSquare Square) = 0;
};

// The tables and the generator must live longer than the rules.
std::unique_ptr<IBattleRules> CreateBattleRules(const FUnitTypeTable & UnitTypes, const FSpellTable & Spells, IRandom & Random);

#endif // BATTLE_I_BATTLE_RULES_H
