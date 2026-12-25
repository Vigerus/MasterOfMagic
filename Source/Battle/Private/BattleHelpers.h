#ifndef BATTLE_BATTLE_HELPERS_H
#define BATTLE_BATTLE_HELPERS_H

#include <algorithm>
#include <cstdint>
#include <cstdlib>

#include "BattleState.h"

// Most values of the original are bytes, and some of them get so high that they wrap.
inline int ToSignedByte(int Value)
{
    return static_cast<int8_t>(Value);
}

inline int ToUnsignedByte(int Value)
{
    return static_cast<uint8_t>(Value);
}

// rag_
inline int GetRangedGroup(const FBattleUnit & Unit)
{
    return Unit.Values.RangedType / 10;
}

// Not thrown weapons, breath and gazes, which only come before a melee attack
inline bool IsShooter(const FBattleUnit & Unit)
{
    return (Unit.Values.RangedType > rat_NONE) && (Unit.Values.RangedType < srat_Thrown);
}

inline bool IsMagicShooter(const FBattleUnit & Unit)
{
    return GetRangedGroup(Unit) == rag_Magic;
}

inline bool IsCaster(const FBattleUnit & Unit)
{
    return (Unit.Values.Immunities & (USA_CASTER_20 | USA_CASTER_40)) != 0;
}

inline bool Has(uint32_t Flags, uint32_t Flag)
{
    return (Flags & Flag) != 0;
}

// Per figure, to divide by. Hits get below 1 when stolen life wraps. Then the original divides by 0 or never ends.
inline int GetSafeHits(const FBattleUnit & Unit)
{
    return std::max(Unit.Values.Hits, 1);
}

inline int GetDistance(FBattleSquare Left, FBattleSquare Right)
{
    return std::max(std::abs(Left.X - Right.X), std::abs(Left.Y - Right.Y));
}

inline void AddTo(FDamage & Sum, const FDamage & Damage)
{
    Sum.Normal += Damage.Normal;
    Sum.Drained += Damage.Drained;
    Sum.Irreversible += Damage.Irreversible;
}

#endif // BATTLE_BATTLE_HELPERS_H
