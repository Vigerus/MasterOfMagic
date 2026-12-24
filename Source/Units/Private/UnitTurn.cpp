#include <algorithm>
#include <array>
#include <cstddef>

#include "IHeroes.h"
#include "IWizards.h"
#include "RandomGenerator.h"
#include "UnitSubsystem.h"

namespace
{

// A unit gets back one hit for this many, and maybe one more.
constexpr int HealRate = 20;
constexpr int HealRateInTown = 10;
constexpr int HealRateWithAnimists = 6;
// Original bug: this only marks who was healed by a healer, but is then used as a rate.
constexpr int HealRateAfterHealer = 66;

constexpr int HealerDivisor = 5;


bool IsTimeRunningFor(FWizardId Owner, FWizardId TimeStop)
{
    return !TimeStop.IsValid() || (Owner == TimeStop);
}


void HealNaturally(FUnit & Unit, int TotalHits, int Rate, IRandom & Random)
{
    if((Unit.Damage > 0) && (Unit.Damage <= TotalHits))
    {
        const int SureHits = (TotalHits - 1) / Rate;
        const int Rest = TotalHits - (SureHits * Rate);
        const int ExtraHits = (Random.Roll(Rate) <= Rest) ? 1 : 0;
        Unit.Damage = std::max(Unit.Damage - SureHits - ExtraHits, 0);
    }
}


void HealByHealer(FUnit & Unit, int TotalHits)
{
    const auto Damage = static_cast<int8_t>(Unit.Damage - (TotalHits / HealerDivisor));     // the original keeps it in 8 bits
    Unit.Damage = std::max<int>(Damage, 0);
}


// Stasis lasts for the first turn, and then until the unit resists.
void UpdateStasis(FUnit & Unit, const std::function<bool(FUnitId)> & ResistsStasis)
{
    if(((Unit.Mutations & C_STASISLINGER) != 0) && ResistsStasis(Unit.Id))
    {
        Unit.Mutations = static_cast<uint8_t>(Unit.Mutations & ~C_STASISLINGER);
    }
    if((Unit.Mutations & C_STASISINIT) != 0)
    {
        Unit.Mutations = static_cast<uint8_t>((Unit.Mutations & ~C_STASISINIT) | C_STASISLINGER);
    }
}

} // namespace


void FUnitSubsystem::RefreshMoves(const FOverlandEnchantmentSet & Enchantments)
{
    for(FUnit & Unit : Units)
    {
        Unit.bIsFinished = (Unit.Order == EUnitOrder::Patrol) || (Unit.Order == EUnitOrder::BuildRoad) || (Unit.Order == EUnitOrder::Casting);
        if((Unit.Order == EUnitOrder::Wait) || (Unit.Order == EUnitOrder::ReachedDestination))
        {
            Unit.Order = EUnitOrder::None;
        }
        Unit.Moves = GetMoves(Unit, Enchantments);
        Unit.MovesLeft = Unit.Moves;
    }
}


void FUnitSubsystem::Train(const FOverlandEnchantmentSet & Enchantments, FWizardId TimeStop, const std::function<bool(FUnitId)> & ResistsStasis)
{
    for(FUnit & Unit : Units)
    {
        if(Enchantments.Has(Unit.Owner, EOverlandEnchantment::HerbMastery) && CanHeal(Unit))
        {
            Unit.Damage = 0;
        }
        UpdateStasis(Unit, ResistsStasis);

        const bool bIsFantastic = (GetInfo(Unit).Abilities & UA_FANTASTIC) != 0;
        const bool bIsUndead = (Unit.Mutations & UM_UNDEAD) != 0;
        if(!bIsFantastic && !bIsUndead && IsTimeRunningFor(Unit.Owner, TimeStop))
        {
            TrainOne(Unit, Enchantments);
        }
    }
    for(const FWizardId Wizard : Wizards.GetAll())
    {
        if(IsTimeRunningFor(Wizard, TimeStop))
        {
            TrainWithArmsmasters(Wizard, Enchantments);
        }
    }
}


void FUnitSubsystem::TrainOne(FUnit & Unit, const FOverlandEnchantmentSet & Enchantments)
{
    const int OldLevel = Unit.Level;
    Unit.Experience++;
    UpdateLevelOf(Unit, Enchantments);
    if(Unit.Hero && (Unit.Level > OldLevel))
    {
        Events.Broadcast(FHeroReachedLevel{Unit.Owner, Unit.Id, Unit.Level});
    }
}


// The heroes in the order of their slots. Those on the square of an earlier one have already helped there.
void FUnitSubsystem::TrainWithArmsmasters(FWizardId Wizard, const FOverlandEnchantmentSet & Enchantments)
{
    std::array<bool, NUM_HERO_SLOTS> bHasHelped = {};
    for(int Slot = 0; Slot < NUM_HERO_SLOTS; Slot++)
    {
        const auto Hero = std::find_if(Units.begin(), Units.end(),
            [&](const FUnit & Unit) { return (Unit.Owner == Wizard) && Unit.Hero && (Unit.Hero->Slot == Slot); });
        if((Hero == Units.end()) || bHasHelped[static_cast<size_t>(Slot)])
        {
            continue;
        }
        const std::vector<size_t> Stack = FindOnSquareOfPlane(Hero->Position);
        const int Experience = GetArmsmasterExperience(Wizard, Stack);
        for(const size_t Index : Stack)
        {
            FUnit & Unit = Units[Index];
            if(Unit.Hero)
            {
                bHasHelped[static_cast<size_t>(Unit.Hero->Slot)] = true;
            }
            else if(Experience > 0)
            {
                Unit.Experience += Experience;
                UpdateLevelOf(Unit, Enchantments);
            }
        }
    }
}


// Only the best armsmaster counts.
int FUnitSubsystem::GetArmsmasterExperience(FWizardId Wizard, const std::vector<size_t> & Stack) const
{
    int Best = 0;
    for(const size_t Index : Stack)
    {
        const FUnit & Unit = Units[Index];
        if(Unit.Hero)
        {
            const uint32_t Abilities = Heroes.Get(Wizard, Unit.Type).Abilities;
            if((Abilities & HSA_ARMSMASTER) != 0)
            {
                Best = std::max(Best, (Unit.Level + 1) * 2);
            }
            else if((Abilities & HSA_ARMSMASTER2) != 0)
            {
                Best = std::max(Best, (Unit.Level + 1) * 3);
            }
        }
    }
    return Best;
}


bool FUnitSubsystem::CanHeal(const FUnit & Unit) const
{
    return (GetInfo(Unit).Race != ERace::Death) && ((Unit.Mutations & UM_UNDEAD) == 0);
}


// For each unit, by its index in Units
std::vector<int> FUnitSubsystem::GetHealRates(const std::vector<FGarrisonedTown> & Towns) const
{
    std::vector<int> Rates(Units.size(), HealRate);
    for(const FGarrisonedTown & Town : Towns)
    {
        int Count = 0;
        for(const size_t Index : FindOnSquareOfPlane(Town.Position))
        {
            if((Units[Index].Owner == Town.Owner) && (Count < MAX_STACK))
            {
                Rates[Index] = Town.bHasAnimistsGuild ? HealRateWithAnimists : HealRateInTown;
                Count++;
            }
        }
    }
    return Rates;
}


void FUnitSubsystem::Heal(const FOverlandEnchantmentSet & Enchantments, FWizardId TimeStop, const std::vector<FGarrisonedTown> & Towns)
{
    const auto GetTotalHits = [&](const FUnit & Unit) { return GetInfo(Unit).Figures * GetMaxHits(Unit, Enchantments); };

    std::vector<int> Rates = GetHealRates(Towns);
    for(size_t Index = 0; Index < Units.size(); Index++)
    {
        FUnit & Unit = Units[Index];
        if(!IsTimeRunningFor(Unit.Owner, TimeStop))
        {
            continue;
        }
        if(CanHeal(Unit))
        {
            HealNaturally(Unit, GetTotalHits(Unit), Rates[Index], Random);
        }
        if((GetInfo(Unit).Abilities & UA_HEALER) != 0)
        {
            for(const size_t Neighbor : FindOnSquareOfPlane(Unit.Position))
            {
                if(CanHeal(Units[Neighbor]) && (Rates[Neighbor] != HealRateAfterHealer))
                {
                    HealByHealer(Units[Neighbor], GetTotalHits(Units[Neighbor]));
                    Rates[Neighbor] = HealRateAfterHealer;
                }
            }
        }
    }
}
