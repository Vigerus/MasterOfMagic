#ifndef CORE_STRONG_ID_H
#define CORE_STRONG_ID_H

#include <compare>
#include <cstddef>
#include <cstdint>
#include <functional>

#include "Archive.h"

// An ID that can not be mixed up with another kind: using FLairId = TStrongId<struct FLairIdTag>;
// Zero means "none".
template<typename TTag>
class TStrongId
{
public:
    constexpr TStrongId() = default;
    constexpr explicit TStrongId(uint32_t InValue) : Value(InValue) {}

    constexpr uint32_t GetValue() const { return Value; }
    constexpr bool IsValid() const { return Value != 0; }

    constexpr auto operator<=>(const TStrongId &) const = default;

    void Serialize(FArchive & Archive) { Archive << Value; }

private:
    uint32_t Value = 0;
};

template<typename TTag>
struct std::hash<TStrongId<TTag>>
{
    size_t operator()(TStrongId<TTag> Id) const noexcept { return std::hash<uint32_t>()(Id.GetValue()); }
};


// Gives out the IDs of one game. All kinds share one counter that is saved, so no number is ever used twice.
class FIdGenerator
{
public:
    template<typename TId>
    TId Create()
    {
        return TId(++LastValue);
    }

    // After taking over objects that already have IDs, up to this one
    void Reserve(uint32_t UsedUntil)
    {
        LastValue = (LastValue < UsedUntil) ? UsedUntil : LastValue;
    }

    void Serialize(FArchive & Archive) { Archive << LastValue; }

private:
    uint32_t LastValue = 0;
};

#endif // CORE_STRONG_ID_H
