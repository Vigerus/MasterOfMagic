#include "UnitSubsystem.h"

#include <utility>

void FHeroGear::Serialize(FArchive & Archive)
{
    Archive << Slot << Name << Items;
    Archive.Require((Slot >= 0) && (Slot < NUM_HERO_SLOTS));
}


void FUnit::Serialize(FArchive & Archive)
{
    Archive << Id << Owner << Type << Position << bIsInTower;
    Archive << Order << Destination << Moves << MovesLeft << bIsFinished << bMoveFailed << Sight << DrawPriority;
    Archive << Level << Experience << Damage << Weapons << Mutations << Enchantments;
    Archive << RoadTurnsLeft << RoadStart << Hero;
}


FUnitSubsystem::FUnitSubsystem(std::vector<FUnit> InUnits)
    : Units(std::move(InUnits))
{
}


const FUnit * FUnitSubsystem::Find(FUnitId Unit) const
{
    for(const FUnit & Candidate : Units)
    {
        if(Candidate.Id == Unit)
        {
            return &Candidate;
        }
    }
    return nullptr;
}


std::vector<FUnitId> FUnitSubsystem::GetAll() const
{
    std::vector<FUnitId> Result;
    for(const FUnit & Unit : Units)
    {
        Result.push_back(Unit.Id);
    }
    return Result;
}


void FUnitSubsystem::Serialize(FArchive & Archive)
{
    Archive.Block("Units", 1, [&] { Archive << Units; });
}


std::unique_ptr<IUnits> CreateUnits(const FUnitTypeTable &, IWizards &, IHeroes &, IItems &, IRandom &, FIdGenerator &, FGameEvents &,
    std::vector<FUnit> Units)
{
    return std::make_unique<FUnitSubsystem>(std::move(Units));
}
