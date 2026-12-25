#ifndef TESTS_BATTLE_TEXT_H
#define TESTS_BATTLE_TEXT_H

#include <string>

#include "BattleState.h"

namespace BattleFakes
{

// The fields that are not the same, one per line. Empty when all are.
std::string DescribeDifference(const FBattleUnit & New, const FBattleUnit & Old);

// Units, sides and field. The world is never changed.
std::string DescribeDifference(const FBattleState & New, const FBattleState & Old);

} // namespace BattleFakes

#endif // TESTS_BATTLE_TEXT_H
