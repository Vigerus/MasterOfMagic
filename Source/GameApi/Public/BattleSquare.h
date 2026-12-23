#ifndef GAMEAPI_BATTLE_SQUARE_H
#define GAMEAPI_BATTLE_SQUARE_H

#include <cstddef>
#include <cstdint>

constexpr int BattleWidth = 21;
constexpr int BattleHeight = 22;
constexpr int BattleSize = BattleWidth * BattleHeight;

// A square of the battlefield.
struct FBattleSquare
{
    int16_t X = 0;
    int16_t Y = 0;

    bool operator==(const FBattleSquare &) const = default;

    // Index in an array with one entry per square, row by row.
    constexpr size_t ToIndex() const { return (static_cast<size_t>(Y) * BattleWidth) + static_cast<size_t>(X); }

    static constexpr FBattleSquare FromIndex(size_t Index)
    {
        return FBattleSquare{static_cast<int16_t>(Index % BattleWidth), static_cast<int16_t>(Index / BattleWidth)};
    }
};

#endif // GAMEAPI_BATTLE_SQUARE_H
