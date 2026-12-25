#ifndef BATTLE_BATTLE_H
#define BATTLE_BATTLE_H

#include <array>
#include <cstddef>
#include <memory>
#include <optional>
#include <span>
#include <vector>

#include "BattleEvents.h"
#include "BattleSquare.h"
#include "BattleState.h"
#include "GameActions.h"
#include "IBattlePathfinder.h"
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

    EBattleSide GetActiveSide() const { return State.ActiveSide; }              // whose turn it is
    int GetRound() const { return State.Round; }
    std::vector<FBattleSquare> GetReachable(FBattleUnitId Unit) const;
    std::optional<FBattleResult> GetResult() const;                             // none: it goes on

    // The defender begins each round. A side can use its units in any order.
    EActionResult Move(FBattleUnitId Unit, FBattleSquare Target);
    EActionResult Attack(FBattleUnitId Attacker, FBattleUnitId Defender);       // shoots or strikes, whatever is better
    EActionResult AttackWall(FBattleUnitId Attacker, FBattleSquare Square);

    EActionResult EndTurn(EBattleSide Side);
    EActionResult Flee(EBattleSide Side);

    // Everything that has happened since the last call, in order
    std::vector<FBattleEvent> TakeEvents();

private:
    std::optional<size_t> FindActive(FBattleUnitId Unit) const;
    // Done: it can act now
    EActionResult CheckActor(FBattleUnitId Unit) const;
    void StartRound();
    void ReportResult();

    const FUnitTypeTable & UnitTypes;
    const FSpellTable & Spells;
    IRandom & Random;
    FBattleState State;
    std::vector<FBattleEvent> Events;
    std::unique_ptr<IBattlePathfinder> Pathfinder = CreateBattlePathfinder();
};

#endif // BATTLE_BATTLE_H
