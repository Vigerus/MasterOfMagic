#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <iterator>

#include "IItems.h"
#include "IWizards.h"
#include "StackMoves.h"
#include "UnitSubsystem.h"

namespace
{

static_assert(IP_FLIGHT == UE_FLIGHT);
static_assert(IP_ENDURANCE == UE_ENDURANCE);

constexpr int FlightMoves = 6;
constexpr int WingMoves = 4;
constexpr int EnduranceMoves = 2;
constexpr int JustCauseFame = 10;

// Mana per turn. Index: bit in UE_
constexpr std::array<int, NUM_UNIT_ENCHANTMENTS> EnchantmentUpkeep =
{
    2, 2, 0, 1, 1, 3, 10, 1, 1, 1, 5, 1, 5, 1, 1, 10, 10, 3, 1, 5, 2, 1, 2, 1, 2, 1, 4, 1, 5, 2, 2, 5
};


bool IsHero(EUnitType Type)
{
    return Type <= EUnitType::HeroChosen;
}


bool IsUndead(const FUnit & Unit)
{
    return (Unit.Mutations & UM_UNDEAD) != 0;
}


// Own ships are faster and those of others slower. Several wizards can keep it at once.
int ApplyWindMastery(int Moves, FWizardId Owner, const FOverlandEnchantmentSet & Enchantments)
{
    const int Friends = Enchantments.Has(Owner, EOverlandEnchantment::WindMastery) ? 1 : 0;
    const int Enemies = Enchantments.Count(EOverlandEnchantment::WindMastery) - Friends;
    if(Friends > Enemies)
    {
        return (Moves * 3) / 2;
    }
    return (Friends < Enemies) ? (Moves / 2) : Moves;
}


// Original bug: the upkeep ends at the first enchantment the unit does not have.
int GetEnchantmentUpkeep(uint32_t Enchantments)
{
    int Upkeep = 0;
    for(size_t Bit = 0; (Bit < EnchantmentUpkeep.size()) && (((Enchantments >> Bit) & 1) != 0); Bit++)
    {
        Upkeep += EnchantmentUpkeep[Bit];
    }
    return Upkeep;
}


int GetHitsForLevel(int Level, bool bIsHero)
{
    return bIsHero ? std::clamp(Level, 0, UNIT_LEVEL_MAX) : (((Level >= UL_ELITE) ? 1 : 0) + std::clamp(Level - 4, 0, 4));
}

} // namespace


uint32_t FUnitSubsystem::GetHeroAbilities(const FUnit & Unit) const
{
    const FHero * Hero = IsHero(Unit.Type) ? GetHeroes(Unit.Owner).Find(Unit.Type) : nullptr;
    return (Hero != nullptr) ? Hero->Abilities : 0;
}


std::vector<const FItem *> FUnitSubsystem::GetItemsOf(const FUnit & Unit) const
{
    std::vector<const FItem *> Result;
    if(Unit.Hero)
    {
        for(const FItemId Id : Unit.Hero->Items)
        {
            if(const FItem * Item = Items.Find(Id))
            {
                Result.push_back(Item);
            }
        }
    }
    return Result;
}


uint32_t FUnitSubsystem::GetItemPowers(const FUnit & Unit) const
{
    uint32_t Powers = 0;
    for(const FItem * Item : GetItemsOf(Unit))
    {
        Powers |= Item->Powers;
    }
    return Powers;
}


int FUnitSubsystem::GetUpkeepPercent(FWizardId Wizard) const
{
    const auto Found = std::find_if(UpkeepPercents.begin(), UpkeepPercents.end(), [Wizard](const FUpkeepPercent & Entry) { return Entry.Wizard == Wizard; });
    return (Found != UpkeepPercents.end()) ? Found->Percent : 100;
}


int FUnitSubsystem::GetGoldUpkeep(FUnitId Unit) const
{
    return GetGoldUpkeep(Get(Unit));
}


int FUnitSubsystem::GetGoldUpkeep(const FUnit & Unit) const
{
    const FUnitTypeInfo & Info = GetInfo(Unit);
    const bool bIsFantastic = (Info.Abilities & UA_FANTASTIC) != 0;
    const bool bIsNoble = (GetHeroAbilities(Unit) & HSA_NOBLE) != 0;
    if(bIsFantastic || bIsNoble || IsUndead(Unit) || (Unit.Type == EUnitType::HeroChosen))
    {
        return 0;
    }
    return (Info.Upkeep * GetUpkeepPercent(Unit.Owner)) / 100;
}


int FUnitSubsystem::GetManaUpkeep(FUnitId Unit) const
{
    return GetManaUpkeep(Get(Unit));
}


int FUnitSubsystem::GetManaUpkeep(const FUnit & Unit) const
{
    const FUnitTypeInfo & Info = GetInfo(Unit);
    int Upkeep = 0;
    if((Info.Abilities & UA_FANTASTIC) != 0)
    {
        Upkeep = IsUndead(Unit) ? ((Info.Upkeep * 3) / 2) : Info.Upkeep;
    }
    // Original bug: meant for The Chosen, but it is true for every type without these two bits, and not for him.
    if((ToIndex(Unit.Type) & 0x22) == 0)
    {
        Upkeep += Info.Upkeep;
    }
    if(HasRetort(Unit.Owner, ERetort::Conjurer))
    {
        Upkeep = ((Upkeep * 3) + 3) / 4;
    }
    return Upkeep + GetEnchantmentUpkeep(Unit.Enchantments);
}


FArmyTotals FUnitSubsystem::GetTotals(FWizardId Wizard) const
{
    FArmyTotals Totals;
    for(const FUnit & Unit : Units)
    {
        if(Unit.Owner != Wizard)
        {
            continue;
        }
        Totals.GoldUpkeep += GetGoldUpkeep(Unit);
        Totals.ManaUpkeep += GetManaUpkeep(Unit);

        const bool bIsFantastic = (GetInfo(Unit).Abilities & UA_FANTASTIC) != 0;
        Totals.NormalUnits += (!bIsFantastic && !IsHero(Unit.Type) && !IsUndead(Unit)) ? 1 : 0;
        if(Unit.Hero)
        {
            // Original bug: legendary heroes give no fame, so HeroFame stays 0.
            const uint32_t Abilities = GetHeroAbilities(Unit);
            Totals.NobleHeroes += ((Abilities & HSA_NOBLE) != 0) ? 1 : 0;
            Totals.SageResearch += ((Abilities & HSA_SAGE) != 0) ? (Unit.Level * 3) : 0;
            Totals.SageResearch += ((Abilities & HSA_SAGE2) != 0) ? (Unit.Level * 9) : 0;
        }
    }
    return Totals;
}


int FUnitSubsystem::GetFame(FWizardId Wizard, const FOverlandEnchantmentSet & Enchantments) const
{
    const int JustCause = Enchantments.Has(Wizard, EOverlandEnchantment::JustCause) ? JustCauseFame : 0;
    return Wizards.Get(Wizard).Fame + GetTotals(Wizard).HeroFame + JustCause;
}


int FUnitSubsystem::GetMoves(FUnitId Unit, const FOverlandEnchantmentSet & Enchantments) const
{
    return GetMoves(Get(Unit), Enchantments);
}


int FUnitSubsystem::GetMoves(const FUnit & Unit, const FOverlandEnchantmentSet & Enchantments) const
{
    const FUnitTypeInfo & Info = GetInfo(Unit);
    const uint32_t SpellsAndItems = Unit.Enchantments | GetItemPowers(Unit);

    int Moves = Info.Moves;
    if((SpellsAndItems & UE_FLIGHT) != 0)
    {
        Moves = std::max(Moves, FlightMoves);
    }
    if((Unit.Mutations & CC_FLIGHT) != 0)
    {
        Moves = std::max(Moves, WingMoves);
    }
    if((SpellsAndItems & UE_ENDURANCE) != 0)
    {
        Moves += EnduranceMoves;
    }
    for(const FItem * Item : GetItemsOf(Unit))
    {
        Moves += Item->Moves;
    }
    return (Info.TransportCapacity > 0) ? ApplyWindMastery(Moves, Unit.Owner, Enchantments) : Moves;
}


int FUnitSubsystem::GetMaxHits(FUnitId Unit, const FOverlandEnchantmentSet & Enchantments) const
{
    return GetMaxHits(Get(Unit), Enchantments);
}


int FUnitSubsystem::GetMaxHits(const FUnit & Unit, const FOverlandEnchantmentSet & Enchantments) const
{
    const bool bHasHeroism = (Unit.Enchantments & UE_HEROISM) != 0;
    const int Level = bHasHeroism ? std::max(Unit.Level, UL_ELITE) : Unit.Level;

    int Hits = GetInfo(Unit).Hits + GetHitsForLevel(Level, Unit.Hero.has_value());
    Hits += ((Unit.Enchantments & UE_BLACK_CHANNELS) != 0) ? 1 : 0;
    // Original bug: Lion Heart from an item does not count here, only in battle.
    Hits += ((Unit.Enchantments & UE_LION_HEART) != 0) ? 3 : 0;
    if(Unit.Hero)
    {
        const uint32_t Abilities = GetHeroAbilities(Unit);
        Hits += ((Abilities & HSA_CONSTITUTION) != 0) ? (Level + 1) : 0;
        Hits += ((Abilities & HSA_CONSTITUTION2) != 0) ? (((Level + 1) * 3) / 2) : 0;
    }
    if(Enchantments.Has(Unit.Owner, EOverlandEnchantment::CharmOfLife))
    {
        Hits += std::max(Hits / 4, 1);
    }
    return Hits;
}


std::vector<FUnit> FUnitSubsystem::GetStack(const std::vector<FUnitId> & Stack) const
{
    std::vector<FUnit> Result;
    std::transform(Stack.begin(), Stack.end(), std::back_inserter(Result), [this](FUnitId Unit) { return Get(Unit); });
    return Result;
}


FStackMoves FUnitSubsystem::GetStackMoves(const std::vector<FUnitId> & Stack) const
{
    return GetStackMoves(GetStack(Stack));
}


FStackMoves FUnitSubsystem::GetStackMoves(const std::vector<FUnit> & Stack) const
{
    std::vector<FTraveller> Travellers;
    int SlowestMoves = 0;
    std::optional<int> CarrierMoves;
    for(const FUnit & Unit : Stack)
    {
        SlowestMoves = Travellers.empty() ? Unit.MovesLeft : std::min(SlowestMoves, Unit.MovesLeft);
        const FTraveller & Traveller = Travellers.emplace_back(Unit, GetInfo(Unit), GetItemPowers(Unit));
        if((Traveller.bIsShip || Traveller.bIsWindWalker) && !CarrierMoves)
        {
            CarrierMoves = Unit.MovesLeft;
        }
    }
    return {CombineMoveAbilities(Travellers), CarrierMoves.value_or(SlowestMoves)};
}


std::vector<FUnitId> FUnitSubsystem::GetBoatRiders(const std::vector<FUnitId> & Stack) const
{
    std::vector<FUnitId> Riders;
    for(const size_t Position : FindBoatRiders(GetStack(Stack)))
    {
        Riders.push_back(Stack[Position]);
    }
    return Riders;
}


std::vector<size_t> FUnitSubsystem::FindBoatRiders(const std::vector<FUnit> & Stack) const
{
    std::vector<size_t> Riders;
    for(size_t Position = 0; Position < Stack.size(); Position++)
    {
        const FUnit & Unit = Stack[Position];
        const FTraveller Traveller(Unit, GetInfo(Unit), GetItemPowers(Unit));
        if(Traveller.bIsWindWalker)
        {
            return {};
        }
        if(Traveller.NeedsShip())
        {
            Riders.push_back(Position);
        }
    }
    return Riders;
}


std::optional<FUnitId> FUnitSubsystem::FindWeakestOfTooMany(FMapPosition Position) const
{
    std::vector<FUnit> Stack;
    for(const size_t Index : FindOnSquareOfPlane(Position))
    {
        Stack.push_back(Units[Index]);
    }
    return (Stack.size() > MAX_STACK) ? std::optional(Stack[FindWeakest(Stack)].Id) : std::nullopt;
}


size_t FUnitSubsystem::FindWeakest(const std::vector<FUnit> & Stack) const
{
    assert(!Stack.empty());
    const auto GetValue = [this](const FUnit & Unit) { return GetGoldUpkeep(Unit) + GetManaUpkeep(Unit) + Unit.Level; };
    // From the back, because the last one goes when several are worth the same
    const auto Weakest = std::min_element(Stack.rbegin(), Stack.rend(),
        [&](const FUnit & Left, const FUnit & Right) { return GetValue(Left) < GetValue(Right); });
    return static_cast<size_t>(std::distance(Weakest, Stack.rend())) - 1;
}
