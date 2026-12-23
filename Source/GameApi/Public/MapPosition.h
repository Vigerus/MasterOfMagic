#ifndef GAMEAPI_MAP_POSITION_H
#define GAMEAPI_MAP_POSITION_H

#include <cstddef>
#include <cstdint>

#include "Archive.h"
#include "WorldDefs.h"

enum class EPlane : int8_t
{
    Arcanus = ARCANUS_PLANE,
    Myrror = MYRROR_PLANE,

    Count
};

// A square of one plane, 60 x 40. The map wraps around from left to right.
struct FMapSquare
{
    int16_t X = 0;
    int16_t Y = 0;

    bool operator==(const FMapSquare &) const = default;

    // Index in an array with one entry per square of a plane, row by row.
    constexpr size_t ToIndex() const { return (static_cast<size_t>(Y) * WORLD_WIDTH) + static_cast<size_t>(X); }

    static constexpr FMapSquare FromIndex(size_t Index)
    {
        return FMapSquare{static_cast<int16_t>(Index % WORLD_WIDTH), static_cast<int16_t>(Index / WORLD_WIDTH)};
    }

    void Serialize(FArchive & Archive)
    {
        Archive << X << Y;
        Archive.Require((X >= 0) && (X < WORLD_WIDTH) && (Y >= 0) && (Y < WORLD_HEIGHT));
    }
};

struct FMapPosition
{
    FMapSquare Square;
    EPlane Plane = EPlane::Arcanus;

    bool operator==(const FMapPosition &) const = default;

    void Serialize(FArchive & Archive) { Archive << Square << Plane; }
};

#endif // GAMEAPI_MAP_POSITION_H
