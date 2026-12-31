#include "TownMemory.h"

#include <algorithm>

#include "Archive.h"

void FSeenTown::Serialize(FArchive & Archive)
{
    Archive << Town << Rebels << MinimumFarmers << Garrison << Turn;
}


void UTownMemory::Remember(const FSeenTown & Seen)
{
    const auto Old = std::ranges::find(Towns, Seen.Town.Position, [](const FSeenTown & Other) { return Other.Town.Position; });
    if(Old != Towns.end())
    {
        *Old = Seen;
    }
    else
    {
        Towns.push_back(Seen);
    }
}


void UTownMemory::Forget(FMapPosition Position)
{
    std::erase_if(Towns, [&](const FSeenTown & Seen) { return Seen.Town.Position == Position; });
}


const FSeenTown * UTownMemory::FindAt(FMapPosition Position) const
{
    const auto Seen = std::ranges::find(Towns, Position, [](const FSeenTown & Other) { return Other.Town.Position; });
    return (Seen != Towns.end()) ? &*Seen : nullptr;
}


void UTownMemory::Serialize(FArchive & Archive)
{
    Archive << Towns;
}
