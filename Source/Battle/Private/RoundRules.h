#ifndef BATTLE_ROUND_RULES_H
#define BATTLE_ROUND_RULES_H

#include <cstddef>
#include <optional>
#include <vector>

#include "BattleEvents.h"
#include "BattleTables.h"

class IRandom;

namespace RoundRules
{

// The next round: what enchantments of the battle do to the units, and new moves for everybody. Gives what the enchantments hit, in order.
std::vector<FUnitHitBySpell> Start(FBattleState & State, const FBattleTables & Tables, IRandom & Random);

// The parts of Start() that come first
void LeakMana(FBattleState & State);
std::vector<FUnitHitBySpell> RollLightning(FBattleState & State, EBattleSide Caster, const FBattleTables & Tables, IRandom & Random);
std::vector<FUnitHitBySpell> RollWrack(FBattleState & State, EBattleSide Caster, IRandom & Random);

// None: it goes on
std::optional<FBattleResult> GetResult(const FBattleState & State);

} // namespace RoundRules

#endif // BATTLE_ROUND_RULES_H
