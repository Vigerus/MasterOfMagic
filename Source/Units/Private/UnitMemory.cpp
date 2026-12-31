#include "UnitMemory.h"

#include "Archive.h"

void FSeenUnit::Serialize(FArchive & Archive)
{
    Archive << Id << Type << Owner << Position << Turn;
}


void UUnitMemory::Remember(const FSeenUnit & Seen)
{
    std::erase_if(Units, [&](const FSeenUnit & Other) { return Other.Id == Seen.Id; });
    Units.push_back(Seen);
}


void UUnitMemory::ForgetAt(FMapPosition Position)
{
    std::erase_if(Units, [&](const FSeenUnit & Seen) { return Seen.Position == Position; });
}


void UUnitMemory::ForgetBefore(int Turn)
{
    std::erase_if(Units, [&](const FSeenUnit & Seen) { return Seen.Turn < Turn; });
}


void UUnitMemory::ChangeIds(const std::function<FUnitId(FUnitId)> & GetNewId)
{
    for(FSeenUnit & Seen : Units)
    {
        Seen.Id = Seen.Id.IsValid() ? GetNewId(Seen.Id) : FUnitId();
    }
}


void UUnitMemory::Serialize(FArchive & Archive)
{
    Archive << Units;
}
