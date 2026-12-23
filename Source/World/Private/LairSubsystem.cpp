#include "LairSubsystem.h"

void FLair::Serialize(FArchive & Archive)
{
    Archive << Id << Type << Position << bIsIntact;
    Archive << Guards;
    Archive << Gold << Mana << SpellRarity << SpecialCount << bHasPrisoner << ItemValues;
    Archive << FoundBy << FoughtBy;
}


std::optional<FLairId> FLairSubsystem::FindAt(FMapPosition Position) const
{
    for(const FLair & Lair : Lairs)
    {
        if(Lair.bIsIntact && (Lair.Position == Position))
        {
            return Lair.Id;
        }
    }
    return std::nullopt;
}


std::optional<FLair> FLairSubsystem::Find(FLairId Lair) const
{
    for(const FLair & Candidate : Lairs)
    {
        if(Candidate.Id == Lair)
        {
            return Candidate;
        }
    }
    return std::nullopt;
}


void FLairSubsystem::Serialize(FArchive & Archive)
{
    Archive.Block("Lairs", 1, [&] { Archive << Lairs; });
}


std::unique_ptr<ILairs> CreateLairs(const FUnitTypeTable &, IWizards &, IUnits &, IItems &, ISpells &, IBattles &, IRandom &, FIdGenerator &,
    FGameEvents &, std::vector<FLair> Lairs)
{
    return std::make_unique<FLairSubsystem>(std::move(Lairs));
}
