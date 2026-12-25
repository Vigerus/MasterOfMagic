#include "Battle.h"

#include <algorithm>
#include <utility>

#include "AttackRules.h"
#include "BattleHelpers.h"
#include "BattleTables.h"
#include "BattleValues.h"

namespace
{

bool CanShoot(const FBattleUnit & Unit)
{
    return IsShooter(Unit) && (Unit.Values.Ranged > 0);
}

} // namespace


UBattle::UBattle(const FBattleSetup & Setup, const FUnitTypeTable & InUnitTypes, const FSpellTable & InSpells, IRandom & InRandom)
    : UnitTypes(InUnitTypes)
    , Spells(InSpells)
    , Random(InRandom)
{
    State.World = Setup.World;
    State.Field = Setup.Field;
    State.Sides = Setup.Sides;
    for(const FBattleParticipant & Participant : Setup.Units)
    {
        FBattleUnit Unit = BattleValues::MakeUnit(Participant.Unit, State.World, {UnitTypes, Spells});
        Unit.Id = FBattleUnitId(static_cast<uint32_t>(State.Units.size() + 1));
        Unit.Square = Participant.Square;
        State.Units.push_back(std::move(Unit));
    }
    BattleValues::UpdateSides(State);
    for(size_t Index = 0; Index < State.Units.size(); Index++)
    {
        BattleValues::UpdateUnit(State, Index, {UnitTypes, Spells});
    }
}


const FBattleUnit * UBattle::Find(FBattleUnitId Unit) const
{
    const auto Found = std::find_if(State.Units.begin(), State.Units.end(), [Unit](const FBattleUnit & Candidate) { return Candidate.Id == Unit; });
    return (Unit.IsValid() && (Found != State.Units.end())) ? &*Found : nullptr;
}


std::optional<size_t> UBattle::FindActive(FBattleUnitId Unit) const
{
    const FBattleUnit * Found = Find(Unit);
    if((Found == nullptr) || (Found->State != EBattleUnitState::Active))
    {
        return std::nullopt;
    }
    return static_cast<size_t>(Found - State.Units.data());
}


EActionResult UBattle::Attack(FBattleUnitId Attacker, FBattleUnitId Defender)
{
    const std::optional<size_t> From = FindActive(Attacker);
    const std::optional<size_t> To = FindActive(Defender);
    if(!From || !To || (State.Units[*From].MovesLeft <= 0) || (State.GetSideOf(State.Units[*From]) == State.GetSideOf(State.Units[*To])))
    {
        return EActionResult::NotPossible;
    }
    if((GetDistance(State.Units[*From].Square, State.Units[*To].Square) > 1) && !CanShoot(State.Units[*From]))
    {
        return EActionResult::NotPossible;
    }
    const std::optional<FAttackOutcome> Outcome = AttackRules::Attack(State, *From, *To, {UnitTypes, Spells}, Random);
    if(!Outcome)
    {
        return EActionResult::NotPossible;
    }
    Events.push_back(FUnitAttacked{*Outcome, State.Units[*From], State.Units[*To]});
    return EActionResult::Done;
}


EActionResult UBattle::AttackWall(FBattleUnitId Attacker, FBattleSquare Square)
{
    const std::optional<size_t> From = FindActive(Attacker);
    if(!From || (State.Units[*From].MovesLeft <= 0) || !AttackRules::CanAttackWall(State, *From, Square))
    {
        return EActionResult::NotPossible;
    }
    const bool bBroke = AttackRules::AttackWall(State, *From, Square, {UnitTypes, Spells}, Random);
    Events.push_back(FWallAttacked{State.Units[*From], Square, bBroke});
    return EActionResult::Done;
}


std::vector<FBattleEvent> UBattle::TakeEvents()
{
    return std::exchange(Events, {});
}
