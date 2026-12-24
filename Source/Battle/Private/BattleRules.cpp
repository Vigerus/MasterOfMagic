#include "BattleRules.h"

FBattleUnit FBattleRules::MakeUnit(const FBattleUnitSource & Source, const FBattleWorld &) const
{
    FBattleUnit Unit;
    Unit.Source = Source;
    Unit.Controller = Source.Owner;
    return Unit;
}


void FBattleRules::UpdateSides(FBattleState &) const {}
void FBattleRules::UpdateValues(FBattleState &, size_t) const {}
int FBattleRules::GetMoves(const FBattleState &, size_t) const { return 0; }

int FBattleRules::GetResistance(const FBattleUnit &, int) const { return 0; }
int FBattleRules::RollResistance(const FBattleUnit &, int, int) { return 0; }
int FBattleRules::GetDefense(const FBattleUnit &, const FAttackKind &) const { return 0; }

int FBattleRules::RollSpellDamage(const FBattleUnit &, ESpell, int) { return 0; }
void FBattleRules::ApplyDamage(FBattleUnit &, const FDamage &) const {}
void FBattleRules::Heal(FBattleState &, size_t, int, bool) const {}

EShotObstacle FBattleRules::GetShotObstacle(const FBattleState &, size_t, size_t) const { return EShotObstacle::None; }
std::optional<bool> FBattleRules::ChoosesToShoot(const FBattleState &, size_t, size_t) const { return std::nullopt; }
FAttackResult FBattleRules::RollAttack(FBattleState &, size_t, size_t, bool) { return {}; }
void FBattleRules::PayForAttack(FBattleState &, size_t, bool) const {}
bool FBattleRules::RollWallDamage(FBattleState &, size_t, FBattleSquare) { return false; }

void FBattleRules::Attack(FBattleState &, size_t, size_t) {}
void FBattleRules::AttackWall(FBattleState &, size_t, FBattleSquare) {}


std::unique_ptr<IBattleRules> CreateBattleRules(const FUnitTypeTable &, const FSpellTable &, IRandom &)
{
    return std::make_unique<FBattleRules>();
}
