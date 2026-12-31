#ifndef UNITS_UNIT_MEMORY_H
#define UNITS_UNIT_MEMORY_H

#include <functional>
#include <span>
#include <vector>

#include "GameIds.h"
#include "MapPosition.h"
#include "UnitTypes.h"

class FArchive;

// A unit of somebody else, where and when the player saw it last
struct FSeenUnit
{
    FUnitId Id;
    EUnitType Type = EUnitType::HeroDwarf;
    FWizardId Owner;                    // none: an independent unit
    FMapPosition Position;
    int Turn = 0;

    bool operator==(const FSeenUnit &) const = default;

    void Serialize(FArchive & Archive);
};

// What one player knows about the units of others. Each unit is in one place: where it was seen last.
class UUnitMemory
{
public:
    void Remember(const FSeenUnit & Seen);
    // The player sees the square, and what is there now.
    void ForgetAt(FMapPosition Position);
    // The knowledge fades: what was seen before this turn is lost.
    void ForgetBefore(int Turn);
    // Of several units on a square, the one shown on the map was remembered first.
    std::span<const FSeenUnit> GetUnits() const { return Units; }

    // The IDs are new after loading. Units without a new one stay, but nobody recognizes them.
    void ChangeIds(const std::function<FUnitId(FUnitId)> & GetNewId);

    void Serialize(FArchive & Archive);

private:
    std::vector<FSeenUnit> Units;
};

#endif // UNITS_UNIT_MEMORY_H
