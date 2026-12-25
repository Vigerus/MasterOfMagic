#ifndef BATTLE_BATTLE_H
#define BATTLE_BATTLE_H

#include <array>
#include <cstddef>
#include <optional>
#include <span>
#include <variant>
#include <vector>

#include "BattleAttack.h"
#include "BattleSquare.h"
#include "BattleState.h"
#include "GameActions.h"
#include "StaticData.h"

class IRandom;

struct FBattleParticipant
{
    FBattleUnitSource Unit;
    FBattleSquare Square;
};

struct FBattleSetup
{
    FBattleWorld World;
    FBattleField Field;
    std::array<FBattleSide, 2> Sides;               // index: EBattleSide
    std::vector<FBattleParticipant> Units;
};

// What the screen shows. The units are as they were after it.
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

using FBattleEvent = std::variant<FUnitAttacked, FWallAttacked>;

// One battle, on the server. Nobody else can change its state.
class UBattle
{
public:
    // The tables and the generator must live longer than the battle.
    UBattle(const FBattleSetup & Setup, const FUnitTypeTable & InUnitTypes, const FSpellTable & InSpells, IRandom & InRandom);

    std::span<const FBattleUnit> GetUnits() const { return State.Units; }       // dead ones stay
    const FBattleUnit * Find(FBattleUnitId Unit) const;
    const FBattleSide & GetSide(EBattleSide Side) const { return State.GetSide(Side); }
    const FBattleField & GetField() const { return State.Field; }

    EActionResult Attack(FBattleUnitId Attacker, FBattleUnitId Defender);       // shoots or strikes, whatever is better
    EActionResult AttackWall(FBattleUnitId Attacker, FBattleSquare Square);

    // Everything that has happened since the last call, in order
    std::vector<FBattleEvent> TakeEvents();

private:
    // None when it is not there or can not act
    std::optional<size_t> FindActive(FBattleUnitId Unit) const;

    const FUnitTypeTable & UnitTypes;
    const FSpellTable & Spells;
    IRandom & Random;
    FBattleState State;
    std::vector<FBattleEvent> Events;
};

#endif // BATTLE_BATTLE_H
