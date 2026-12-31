#ifndef TOWNS_TOWN_MEMORY_H
#define TOWNS_TOWN_MEMORY_H

#include <optional>
#include <span>
#include <vector>

#include "ITowns.h"
#include "MapPosition.h"
#include "UnitTypes.h"

class FArchive;

// A town of somebody else, as the player saw it last
struct FSeenTown
{
    FTown Town;
    int Rebels = 0;                                     // they depend on the garrison and the taxes of that time
    int MinimumFarmers = 0;
    std::optional<std::vector<EUnitType>> Garrison;     // none: the town is known, but was never in sight
    int Turn = 0;

    bool operator==(const FSeenTown &) const = default;

    void Serialize(FArchive & Archive);
};

// What one player knows about the towns of others. By position: a town can be gone, and nobody has told him.
class UTownMemory
{
public:
    void Remember(const FSeenTown & Seen);
    void Forget(FMapPosition Position);
    // None when he does not know of a town there. Do not keep the pointer.
    const FSeenTown * FindAt(FMapPosition Position) const;
    std::span<const FSeenTown> GetTowns() const { return Towns; }

    void Serialize(FArchive & Archive);

private:
    std::vector<FSeenTown> Towns;
};

#endif // TOWNS_TOWN_MEMORY_H
