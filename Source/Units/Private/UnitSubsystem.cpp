#include "UnitSubsystem.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <iterator>
#include <utility>

#include "IItems.h"
#include "IWizards.h"
#include "RandomGenerator.h"
#include "UnitLevels.h"

namespace
{

constexpr int NoRangedAttack = -1;      // FUnitTypeInfo::RangedType
constexpr uint8_t WeaponBits = 0x03;    // in the original the weapons are in the same byte as the mutations


bool IsOnSquare(const FUnit & Unit, FMapPosition Position)
{
    return (Unit.Position.Square == Position.Square) && ((Unit.Position.Plane == Position.Plane) || Unit.bIsInTower);
}

} // namespace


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
    Archive.Require(Id.IsValid());
    Archive.Require((Weapons >= wq_Normal) && (Weapons <= wq_Adamantium) && ((Mutations & WeaponBits) == 0));
    Archive.Require(!Hero || (Owner.IsValid() && (Type <= EUnitType::HeroChosen)));
}


FUnitSubsystem::FUnitSubsystem(const FUnitTypeTable & InUnitTypes, const IWizards & InWizards, IItems & InItems, IRandom & InRandom,
    FIdGenerator & InIds, FGameEvents & InEvents, std::vector<FUnit> InUnits)
    : UnitTypes(InUnitTypes)
    , Wizards(InWizards)
    , Items(InItems)
    , Random(InRandom)
    , Ids(InIds)
    , Events(InEvents)
{
    FUnitSubsystem::TakeOver(std::move(InUnits));
}


void FUnitSubsystem::TakeOver(std::vector<FUnit> InUnits)
{
    Units = std::move(InUnits);
    for(const FUnit & Unit : Units)
    {
        Ids.Reserve(Unit.Id.GetValue());
    }
}


void FUnitSubsystem::Overwrite(const FUnit & Unit)
{
    Change(Unit.Id) = Unit;
}


FUnitId FUnitSubsystem::Adopt(const FUnit & Unit)
{
    Units.push_back(Unit);
    Units.back().Id = Ids.Create<FUnitId>();
    return Units.back().Id;
}


void FUnitSubsystem::Forget(FUnitId Unit)
{
    if(const FUnit * Forgotten = Find(Unit); (Forgotten != nullptr) && Forgotten->Hero)
    {
        const FHero * Hero = GetHeroes(Forgotten->Owner).Find(Forgotten->Type);
        if((Hero != nullptr) && (Hero->Unit == Unit))
        {
            ChangeHeroes(Forgotten->Owner).Lose(Forgotten->Type);
        }
    }
    std::erase_if(Units, [Unit](const FUnit & Candidate) { return Candidate.Id == Unit; });
}


std::optional<FUnitId> FUnitSubsystem::Create(const FNewUnit & NewUnit, const FOverlandEnchantmentSet & Enchantments)
{
    const int UnitCount = static_cast<int>(Units.size());
    if((UnitCount > NewUnit.Limit) || (UnitCount >= MAX_UNIT_COUNT))
    {
        return std::nullopt;
    }
    return Adopt(Make(NewUnit, Enchantments));
}


FUnit FUnitSubsystem::Make(const FNewUnit & NewUnit, const FOverlandEnchantmentSet & Enchantments)
{
    FUnit Unit;
    Unit.Owner = NewUnit.Owner;
    Unit.Type = NewUnit.Type;
    Unit.Position = NewUnit.Position;
    Unit.Moves = GetInfo(Unit).Moves;
    Unit.Sight = GetInfo(Unit).Sight;
    Unit.bIsFinished = true;
    Unit.Weapons = NewUnit.Weapons;
    Unit.Experience = NewUnit.Experience;

    if(NewUnit.bIsFromTown)
    {
        AddTownBonuses(Unit, Enchantments);
    }
    if(NewUnit.Level)
    {
        Unit.Level = *NewUnit.Level;
        Unit.Experience = GetExperienceForLevel(Unit.Level);
    }
    else if(NewUnit.bIsFromTown || (NewUnit.Experience > 0))
    {
        UpdateLevel(Unit, Enchantments);
    }
    return Unit;
}


void FUnitSubsystem::AddTownBonuses(FUnit & Unit, const FOverlandEnchantmentSet & Enchantments)
{
    if((Unit.Weapons == wq_Normal) && HasRetort(Unit.Owner, ERetort::Alchemy))
    {
        Unit.Weapons = wq_Magic;
    }
    const bool bIsFantastic = (GetInfo(Unit).Abilities & UA_FANTASTIC) != 0;
    if(Enchantments.Has(Unit.Owner, EOverlandEnchantment::ChaosSurge) && !bIsFantastic)
    {
        ApplyChaosChannels(Unit);
    }
}


void FUnitSubsystem::Remove(FUnitId Unit, EUnitLoss Loss)
{
    const size_t Index = FindIndex(Unit);
    assert((Index < Units.size()) && "no unit with this ID");
    if(Index < Units.size())
    {
        ReleaseHero(Units[Index], Loss);
        Units.erase(Units.begin() + static_cast<std::ptrdiff_t>(Index));
    }
}


const FUnit * FUnitSubsystem::Find(FUnitId Unit) const
{
    const size_t Index = FindIndex(Unit);
    return (Index < Units.size()) ? &Units[Index] : nullptr;
}


size_t FUnitSubsystem::FindIndex(FUnitId Unit) const
{
    // The old code asks for units millions of times. IDs are given out one after the other, so they nearly always rise.
    size_t First = 0;
    size_t Count = Units.size();
    while(Count > 0)
    {
        const size_t Half = Count / 2;
        if(Units[First + Half].Id < Unit)
        {
            First += Half + 1;
            Count -= Half + 1;
        }
        else
        {
            Count = Half;
        }
    }
    if((First < Units.size()) && (Units[First].Id == Unit))
    {
        return First;
    }
    // After TakeOver() they can be in any order.
    const auto Found = std::find_if(Units.begin(), Units.end(), [Unit](const FUnit & Candidate) { return Candidate.Id == Unit; });
    return static_cast<size_t>(Found - Units.begin());
}


const FUnit & FUnitSubsystem::Get(FUnitId Unit) const
{
    const FUnit * Found = Find(Unit);
    assert((Found != nullptr) && "no unit with this ID");
    return (Found != nullptr) ? *Found : Nobody;
}


FUnit & FUnitSubsystem::Change(FUnitId Unit)
{
    const size_t Index = FindIndex(Unit);
    assert((Index < Units.size()) && "no unit with this ID");
    if(Index == Units.size())
    {
        Nobody = FUnit();
        return Nobody;
    }
    return Units[Index];
}


std::vector<FUnitId> FUnitSubsystem::GetAll() const
{
    std::vector<FUnitId> Result;
    std::transform(Units.begin(), Units.end(), std::back_inserter(Result), [](const FUnit & Unit) { return Unit.Id; });
    return Result;
}


std::vector<FUnitId> FUnitSubsystem::GetAt(FMapPosition Position) const
{
    std::vector<FUnitId> Result;
    for(const FUnit & Unit : Units)
    {
        if(IsOnSquare(Unit, Position))
        {
            Result.push_back(Unit.Id);
        }
    }
    return Result;
}


int FUnitSubsystem::CountAt(FMapPosition Position, FWizardId Wizard) const
{
    return static_cast<int>(std::count_if(Units.begin(), Units.end(),
        [&](const FUnit & Unit) { return (Unit.Owner == Wizard) && IsOnSquare(Unit, Position); }));
}


std::vector<size_t> FUnitSubsystem::FindOnSquareOfPlane(FMapPosition Position) const
{
    std::vector<size_t> Result;
    for(size_t Index = 0; Index < Units.size(); Index++)
    {
        if(Units[Index].Position == Position)
        {
            Result.push_back(Index);
        }
    }
    return Result;
}


void FUnitSubsystem::SetOwner(FUnitId Unit, FWizardId Owner)
{
    FUnit & Changed = Change(Unit);
    assert(!Changed.Hero && "a hero belongs to the list of one wizard");
    Changed.Owner = Owner;
}


void FUnitSubsystem::SetPosition(FUnitId Unit, FMapPosition Position, bool bIsInTower)
{
    FUnit & Changed = Change(Unit);
    Changed.Position = Position;
    Changed.bIsInTower = bIsInTower;
}


void FUnitSubsystem::SetOrder(FUnitId Unit, EUnitOrder Order, FMapSquare Destination)
{
    FUnit & Changed = Change(Unit);
    Changed.Order = Order;
    Changed.Destination = Destination;
}


void FUnitSubsystem::SetMovesLeft(FUnitId Unit, int MovesLeft)
{
    Change(Unit).MovesLeft = MovesLeft;
}


void FUnitSubsystem::SetFinished(FUnitId Unit, bool bIsFinished)
{
    Change(Unit).bIsFinished = bIsFinished;
}


void FUnitSubsystem::SetRoad(FUnitId Unit, int TurnsLeft, FMapSquare Start)
{
    FUnit & Changed = Change(Unit);
    Changed.RoadTurnsLeft = TurnsLeft;
    Changed.RoadStart = Start;
}


void FUnitSubsystem::SetDamage(FUnitId Unit, int Damage)
{
    Change(Unit).Damage = static_cast<int8_t>(Damage);      // the original keeps it in 8 bits
}


void FUnitSubsystem::SetEnchantments(FUnitId Unit, uint32_t UnitEnchantments)
{
    Change(Unit).Enchantments = UnitEnchantments;
}


void FUnitSubsystem::SetMutations(FUnitId Unit, uint8_t Mutations)
{
    assert((Mutations & WeaponBits) == 0);
    Change(Unit).Mutations = static_cast<uint8_t>(Mutations & ~WeaponBits);
}


void FUnitSubsystem::ApplyChaosChannels(FUnitId Unit)
{
    ApplyChaosChannels(Change(Unit));
}


void FUnitSubsystem::ApplyChaosChannels(FUnit & Unit)
{
    const FUnitTypeInfo & Info = GetInfo(Unit);
    const bool bCanGetWings = (Info.MoveFlags & (MV_FLYING | MV_SAILING)) == 0;
    // Original bug: probably meant for the breath, which is a ranged attack.
    const bool bCanGetArmor = (Info.RangedType == NoRangedAttack);

    constexpr std::array ChaosMutations = {CC_FLIGHT, CC_ARMOR, CC_BREATH};
    const std::array bIsPossible = {bCanGetWings, bCanGetArmor, true};

    size_t Rolled = 0;
    do
    {
        Rolled = static_cast<size_t>(Random.Roll(static_cast<int>(ChaosMutations.size())) - 1);
    }
    while(!bIsPossible[Rolled]);
    Unit.Mutations = static_cast<uint8_t>(Unit.Mutations | ChaosMutations[Rolled]);
}


void FUnitSubsystem::AddExperience(FUnitId Unit, int Experience)
{
    Change(Unit).Experience += Experience;
}


void FUnitSubsystem::UpdateLevel(FUnitId Unit, const FOverlandEnchantmentSet & Enchantments)
{
    UpdateLevel(Change(Unit), Enchantments);
}


void FUnitSubsystem::SetMoveFailed(FUnitId Unit, bool bMoveFailed)
{
    Change(Unit).bMoveFailed = bMoveFailed;
}


void FUnitSubsystem::SetDrawPriority(FUnitId Unit, int DrawPriority)
{
    Change(Unit).DrawPriority = DrawPriority;
}


void FUnitSubsystem::UpdateLevel(FUnit & Unit, const FOverlandEnchantmentSet & Enchantments) const
{
    ::UpdateLevel(Unit, {HasRetort(Unit.Owner, ERetort::Warlord), Enchantments.Has(Unit.Owner, EOverlandEnchantment::Crusade)});
}


void FUnitSubsystem::UpdateBaseLevel(FUnit & Unit) const
{
    Unit.Level = ::UpdateBaseLevel(Unit);
}


const FUnitTypeInfo & FUnitSubsystem::GetInfo(const FUnit & Unit) const
{
    return UnitTypes[static_cast<size_t>(ToIndex(Unit.Type))];
}


bool FUnitSubsystem::HasRetort(FWizardId Wizard, ERetort Retort) const
{
    return Wizard.IsValid() && Wizards.Get(Wizard).HasRetort(Retort);
}


void FUnitSubsystem::SetUpkeepPercent(FWizardId Wizard, int Percent)
{
    std::erase_if(UpkeepPercents, [Wizard](const FUpkeepPercent & Entry) { return Entry.Wizard == Wizard; });
    UpkeepPercents.push_back({Wizard, Percent});
}


bool FUnitSubsystem::IsValid() const
{
    std::vector<FUnitId> SortedIds = GetAll();
    std::sort(SortedIds.begin(), SortedIds.end());
    const bool bHasDuplicateIds = std::adjacent_find(SortedIds.begin(), SortedIds.end()) != SortedIds.end();

    std::vector<std::pair<FWizardId, int>> HeroSlots;
    for(const FUnit & Unit : Units)
    {
        if(Unit.Hero)
        {
            HeroSlots.emplace_back(Unit.Owner, Unit.Hero->Slot);
        }
    }
    std::sort(HeroSlots.begin(), HeroSlots.end());
    const bool bHasDuplicateSlots = std::adjacent_find(HeroSlots.begin(), HeroSlots.end()) != HeroSlots.end();

    const bool bHasAllTypes = std::all_of(Units.begin(), Units.end(),
        [this](const FUnit & Unit) { return static_cast<size_t>(ToIndex(Unit.Type)) < UnitTypes.size(); });

    std::vector<FWizardId> Owners;
    std::transform(AllHeroes.begin(), AllHeroes.end(), std::back_inserter(Owners), [](const FHeroesOfWizard & Heroes) { return Heroes.Wizard; });
    std::sort(Owners.begin(), Owners.end());
    const bool bHasValidOwners = std::all_of(Owners.begin(), Owners.end(), [](FWizardId Wizard) { return Wizard.IsValid(); })
        && (std::adjacent_find(Owners.begin(), Owners.end()) == Owners.end());
    return !bHasDuplicateIds && !bHasDuplicateSlots && bHasAllTypes && bHasValidOwners;
}


void FUnitSubsystem::Serialize(FArchive & Archive)
{
    Archive.Block("Units", 1, [&]
    {
        Archive << Units << AllHeroes << UpkeepPercents;
        Archive.Require(IsValid());
    });
}


std::unique_ptr<IUnits> CreateUnits(const FUnitTypeTable & UnitTypes, IWizards & Wizards, IItems & Items, IRandom & Random,
    FIdGenerator & Ids, FGameEvents & Events, std::vector<FUnit> Units)
{
    return std::make_unique<FUnitSubsystem>(UnitTypes, Wizards, Items, Random, Ids, Events, std::move(Units));
}
