#include "Walls.h"

#include "BattleHelpers.h"
#include "BattleTables.h"
#include "DamageRules.h"

namespace
{

// The four squares in the middle of the town
bool IsInMiddle(FBattleSquare Square)
{
    return (Square.X > BattleTownX) && (Square.X < BattleTownX + BattleTownSize - 1) && (Square.Y > BattleTownY) && (Square.Y < BattleTownY + BattleTownSize - 1);
}

} // namespace


bool HasIntactWall(const FBattleField & Field, FBattleSquare Square)
{
    if(!Field.bHasWalls || !FBattleField::IsInTown(Square) || IsInMiddle(Square))
    {
        return false;
    }
    return Field.Walls[static_cast<size_t>(Square.Y - BattleTownY)][static_cast<size_t>(Square.X - BattleTownX)] == EWallState::Intact;
}


void BreakWall(FBattleField & Field, FBattleSquare Square)
{
    Field.Walls[static_cast<size_t>(Square.Y - BattleTownY)][static_cast<size_t>(Square.X - BattleTownX)] = EWallState::Broken;
}


bool CanCrushWall(const FBattleState & State, const FBattleUnit & Unit, FBattleSquare Square)
{
    return Has(Unit.Values.Abilities, UA_WALLCRUSHER) && (State.GetSideOf(Unit) == EBattleSide::Attacker) && HasIntactWall(State.Field, Square);
}


FDamage RollWallOfFire(const FBattleField & Field, FBattleUnit & Unit, const FBattleTables & Tables, IRandom & Random)
{
    const bool bAvoidsIt = Has(Unit.Values.MoveFlags, MV_FLYING | MV_TELEPORT | MV_MERGING);
    if(Field.bHasWallOfFire && !bAvoidsIt && !FBattleField::IsInTown(Unit.Square) && FBattleField::IsInTown(Unit.Target))
    {
        const FDamage Damage{DamageRules::RollSpell(Unit, ESpell::Fireball, 0, Tables, Random)};
        DamageRules::Apply(Unit, Damage);
        return Damage;
    }
    return FDamage();
}
