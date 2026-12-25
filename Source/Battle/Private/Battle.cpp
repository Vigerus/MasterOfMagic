#include "Battle.h"

#include <algorithm>
#include <utility>

#include "AttackRules.h"
#include "BattleHelpers.h"
#include "BattleTables.h"
#include "BattleValues.h"
#include "MovementRules.h"
#include "RoundRules.h"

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
    StartRound();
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


EActionResult UBattle::CheckActor(FBattleUnitId Unit) const
{
    const std::optional<size_t> Index = FindActive(Unit);
    if(!Index || GetResult())
    {
        return EActionResult::NotPossible;
    }
    if(State.GetSideOf(State.Units[*Index]) != State.ActiveSide)
    {
        return EActionResult::NotYourTurn;
    }
    return (State.Units[*Index].MovesLeft > 0) ? EActionResult::Done : EActionResult::NotPossible;
}


std::vector<FBattleSquare> UBattle::GetReachable(FBattleUnitId Unit) const
{
    std::vector<FBattleSquare> Squares;
    if(const std::optional<size_t> Index = FindActive(Unit))
    {
        const std::array<bool, BattleSize> Reachable = MovementRules::GetReachable(State, *Index, *Pathfinder);
        for(size_t Square = 0; Square < Reachable.size(); Square++)
        {
            if(Reachable[Square])
            {
                Squares.push_back(FBattleSquare::FromIndex(Square));
            }
        }
    }
    return Squares;
}


std::optional<FBattleResult> UBattle::GetResult() const
{
    return RoundRules::GetResult(State);
}


EActionResult UBattle::Move(FBattleUnitId Unit, FBattleSquare Target)
{
    const EActionResult Check = CheckActor(Unit);
    if(Check != EActionResult::Done)
    {
        return Check;
    }
    const size_t Index = *FindActive(Unit);
    const std::vector<FBattleSquare> Reachable = GetReachable(Unit);
    if(std::find(Reachable.begin(), Reachable.end(), Target) == Reachable.end())
    {
        return EActionResult::NotPossible;
    }
    const FBattleMove Done = MovementRules::Move(State, Index, Target, *Pathfinder, {UnitTypes, Spells}, Random);
    Events.push_back(FUnitMoved{State.Units[Index], Done.Path, Done.FireDamage, Done.bTeleported});
    ReportResult();
    return EActionResult::Done;
}


EActionResult UBattle::Attack(FBattleUnitId Attacker, FBattleUnitId Defender)
{
    const EActionResult Check = CheckActor(Attacker);
    if(Check != EActionResult::Done)
    {
        return Check;
    }
    const size_t From = *FindActive(Attacker);
    const std::optional<size_t> To = FindActive(Defender);
    if(!To || (State.GetSideOf(State.Units[From]) == State.GetSideOf(State.Units[*To])))
    {
        return EActionResult::NotPossible;
    }
    if((GetDistance(State.Units[From].Square, State.Units[*To].Square) > 1) && !CanShoot(State.Units[From]))
    {
        return EActionResult::NotPossible;
    }
    const std::optional<FAttackOutcome> Outcome = AttackRules::Attack(State, From, *To, {UnitTypes, Spells}, Random);
    if(!Outcome)
    {
        return EActionResult::NotPossible;
    }
    Events.push_back(FUnitAttacked{*Outcome, State.Units[From], State.Units[*To]});
    ReportResult();
    return EActionResult::Done;
}


EActionResult UBattle::AttackWall(FBattleUnitId Attacker, FBattleSquare Square)
{
    const EActionResult Check = CheckActor(Attacker);
    if(Check != EActionResult::Done)
    {
        return Check;
    }
    const size_t From = *FindActive(Attacker);
    if(!AttackRules::CanAttackWall(State, From, Square) || ((GetDistance(State.Units[From].Square, Square) > 1) && !CanShoot(State.Units[From])))
    {
        return EActionResult::NotPossible;
    }
    const bool bBroke = AttackRules::AttackWall(State, From, Square, {UnitTypes, Spells}, Random);
    Events.push_back(FWallAttacked{State.Units[From], Square, bBroke});
    return EActionResult::Done;
}


EActionResult UBattle::EndTurn(EBattleSide Side)
{
    if(GetResult())
    {
        return EActionResult::NotPossible;
    }
    if(Side != State.ActiveSide)
    {
        return EActionResult::NotYourTurn;
    }
    if(Side == EBattleSide::Attacker)
    {
        StartRound();
        return EActionResult::Done;
    }
    State.ActiveSide = EBattleSide::Attacker;
    Events.push_back(FTurnStarted{EBattleSide::Attacker});
    return EActionResult::Done;
}


EActionResult UBattle::Flee(EBattleSide Side)
{
    if(GetResult())
    {
        return EActionResult::NotPossible;
    }
    if(Side != State.ActiveSide)
    {
        return EActionResult::NotYourTurn;
    }
    for(FBattleUnit & Unit : State.Units)
    {
        if((Unit.State == EBattleUnitState::Active) && (State.GetSideOf(Unit) == Side))
        {
            Unit.State = EBattleUnitState::Fleeing;
        }
    }
    State.FledSide = Side;
    ReportResult();
    return EActionResult::Done;
}


void UBattle::StartRound()
{
    const std::vector<FUnitHitBySpell> Hits = RoundRules::Start(State, {UnitTypes, Spells}, Random);
    Events.insert(Events.end(), Hits.begin(), Hits.end());
    Events.push_back(FRoundStarted{State.Round, State.Units});
    if(GetResult())
    {
        ReportResult();
        return;
    }
    Events.push_back(FTurnStarted{State.ActiveSide});
}


void UBattle::ReportResult()
{
    if(const std::optional<FBattleResult> Result = GetResult())
    {
        Events.push_back(*Result);
    }
}


std::vector<FBattleEvent> UBattle::TakeEvents()
{
    return std::exchange(Events, {});
}
