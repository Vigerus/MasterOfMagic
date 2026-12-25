#include "AttackRules.h"

#include <algorithm>
#include <cassert>

#include "AttackRoll.h"
#include "BattleHelpers.h"
#include "BattleValues.h"
#include "DamageRules.h"
#include "RandomGenerator.h"
#include "Walls.h"

namespace
{

constexpr int MovesForShot = 20;
constexpr int ManaForShot = 3;
constexpr int ManaToShootAgain = 3;
constexpr int ManaToShootAgainAfterWall = 5;
constexpr int WallCrushingPercent = 50;
constexpr int WallCrushingFromAfarPercent = 25;


bool SeesIllusions(const FBattleUnit & Unit)
{
    return Has(Unit.GetAllEnchantments(), UE_TRUE_SIGHT) || Has(Unit.Values.Immunities, USA_IMMUNITY_ILLUSION);
}


bool IsInvisible(const FBattleUnit & Unit)
{
    return Has(Unit.GetAllEnchantments(), UE_INVISIBILITY) || Has(Unit.Values.Abilities, UA_INVISIBILITY);
}


// Next to each other the better attack counts. A melee attack counts only half.
bool PrefersToShoot(const FBattleUnit & Attacker, const FBattleUnit & Defender)
{
    if(!IsShooter(Attacker) || (Attacker.Values.Ranged <= Attacker.Values.Melee / 2))
    {
        return false;
    }
    // Original bug: Righteousness is forgotten.
    const uint32_t Immunities = Defender.Values.Immunities;
    const bool bIsImmune = ((GetRangedGroup(Attacker) == rag_Missile) && Has(Immunities, USA_IMMUNITY_MISSILES))
        || (IsMagicShooter(Attacker) && Has(Immunities, USA_IMMUNITY_MAGIC));
    return !bIsImmune;
}


void StopShooting(FBattleUnit & Unit)
{
    Unit.Values.RangedType = rat_UNDEF;
    Unit.Values.Ranged = 0;
}


void PayMana(FBattleUnit & Unit, int NeededForNext)
{
    Unit.Mana = std::max(Unit.Mana - ManaForShot, 0);
    if(Unit.Mana < NeededForNext)
    {
        StopShooting(Unit);
    }
}


void PayAmmo(FBattleUnit & Unit)
{
    Unit.Ammo = ToSignedByte(Unit.Ammo - 1);
    if(Unit.Ammo <= 0)
    {
        StopShooting(Unit);
    }
}


void PayMoves(FBattleUnit & Unit, int Moves, int Lowest)
{
    Unit.MovesLeft = std::max(ToSignedByte(Unit.MovesLeft - Moves), Lowest);
}


int GetMovesForStrike(const FBattleState & State, size_t Attacker, const FBattleTables & Tables)
{
    return (BattleValues::GetMoves(State, Attacker, Tables) + 1) / 2;
}

} // namespace


EShotObstacle AttackRules::GetShotObstacle(const FBattleState & State, size_t Attacker, size_t Defender)
{
    const FBattleUnit & Shooter = State.Units[Attacker];
    const FBattleUnit & Target = State.Units[Defender];
    // Original bug: units that are immune to illusions without True Sight can not see through the wall.
    const bool bIsBehindDarkness = State.Field.bHasWallOfDarkness && !Has(Shooter.GetAllEnchantments(), UE_TRUE_SIGHT)
        && FBattleField::IsInTown(Target.Square) && !FBattleField::IsInTown(Shooter.Square);
    if(bIsBehindDarkness)
    {
        return EShotObstacle::WallOfDarkness;
    }
    return (IsInvisible(Target) && !SeesIllusions(Shooter)) ? EShotObstacle::Invisible : EShotObstacle::None;
}


std::optional<bool> AttackRules::ChoosesToShoot(const FBattleState & State, size_t Attacker, size_t Defender)
{
    const FBattleUnit & Shooter = State.Units[Attacker];
    const FBattleUnit & Target = State.Units[Defender];
    const bool bHasObstacle = (GetShotObstacle(State, Attacker, Defender) != EShotObstacle::None);
    if(GetDistance(Shooter.Square, Target.Square) > 1)
    {
        return bHasObstacle ? std::nullopt : std::optional(true);
    }
    return !bHasObstacle && PrefersToShoot(Shooter, Target);
}


FAttackResult AttackRules::Roll(FBattleState & State, size_t Attacker, size_t Defender, bool bShoots, const FBattleTables & Tables, IRandom & Random)
{
    UAttackRoll AttackRoll(Tables, Random, State, Attacker, Defender);
    return bShoots ? AttackRoll.Shoot() : AttackRoll.Strike();
}


void AttackRules::Pay(FBattleState & State, size_t Attacker, bool bShoots, const FBattleTables & Tables)
{
    FBattleUnit & Unit = State.Units[Attacker];
    if(!bShoots)
    {
        PayMoves(Unit, GetMovesForStrike(State, Attacker, Tables), 0);
        return;
    }
    // Original bug: meant to end the turn, but very fast units can go on.
    PayMoves(Unit, MovesForShot, 0);
    if((Unit.Source.Hero || IsCaster(Unit)) && IsMagicShooter(Unit))
    {
        PayMana(Unit, ManaToShootAgain);
    }
    else
    {
        PayAmmo(Unit);
    }
}


bool AttackRules::RollWallDamage(FBattleState & State, size_t Attacker, FBattleSquare Square, IRandom & Random)
{
    const FBattleUnit & Unit = State.Units[Attacker];
    if(!CanCrushWall(State, Unit, Square))
    {
        return false;
    }
    const int Percent = (GetDistance(Unit.Square, Square) > 1) ? WallCrushingFromAfarPercent : WallCrushingPercent;
    if(Random.Roll(100) > Percent)
    {
        return false;
    }
    BreakWall(State.Field, Square);
    return true;
}


std::optional<FAttackOutcome> AttackRules::Attack(FBattleState & State, size_t Attacker, size_t Defender, const FBattleTables & Tables, IRandom & Random)
{
    assert(Attacker != Defender);
    const std::optional<bool> bShoots = ChoosesToShoot(State, Attacker, Defender);
    if(!bShoots)
    {
        return std::nullopt;
    }
    const FBattleSquare Square = State.Units[Defender].Square;
    State.Units[Attacker].Target = Square;      // before the roll, for the Wall of Fire
    const FAttackResult Result = Roll(State, Attacker, Defender, *bShoots, Tables, Random);
    if(!*bShoots)
    {
        State.Units[Defender].Target = State.Units[Attacker].Square;
    }
    State.Units[Defender].AttackCount = ToSignedByte(State.Units[Defender].AttackCount + 1);
    Pay(State, Attacker, *bShoots, Tables);
    DamageRules::Apply(State.Units[Defender], Result.Defender);
    DamageRules::Apply(State.Units[Attacker], Result.Attacker);
    return FAttackOutcome{*bShoots, Result, RollWallDamage(State, Attacker, Square, Random)};
}


bool AttackRules::CanAttackWall(const FBattleState & State, size_t Attacker, FBattleSquare Square)
{
    return CanCrushWall(State, State.Units[Attacker], Square);
}


bool AttackRules::AttackWall(FBattleState & State, size_t Attacker, FBattleSquare Square, const FBattleTables & Tables, IRandom & Random)
{
    FBattleUnit & Unit = State.Units[Attacker];
    if(!CanAttackWall(State, Attacker, Square))
    {
        return false;
    }
    Unit.Target = Square;
    const bool bBroke = RollWallDamage(State, Attacker, Square, Random);
    // Original bug: the moves can become negative, casters who are no heroes pay with ammo, and a hero needs more mana than after other shots.
    constexpr int NoLimit = -128;
    if(GetDistance(Unit.Square, Square) <= 1)
    {
        PayMoves(Unit, GetMovesForStrike(State, Attacker, Tables), NoLimit);
        return bBroke;
    }
    PayMoves(Unit, MovesForShot, NoLimit);
    if(Unit.Source.Hero && IsMagicShooter(Unit))
    {
        PayMana(Unit, ManaToShootAgainAfterWall);
    }
    else
    {
        PayAmmo(Unit);
    }
    return bBroke;
}
