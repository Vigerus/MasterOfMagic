#include "HeroAbilities.h"

#include <array>

#include "HeroDefs.h"
#include "RandomGenerator.h"
#include "UnitDefs.h"

namespace
{

using EPicks = FHeroTypeInfo::EPicks;

// rat_Fireball to rat_Nat_Bolt
constexpr int FirstSuperArcaneRangedType = 31;
constexpr int LastSuperArcaneRangedType = 38;

struct FAbility
{
    EPicks Picks;                   // who can get it
    uint32_t Normal;                // HSA_
    uint32_t Super;                 // replaces the normal one when it is rolled again. 0: can be had only once
};

// In the order of the dice
constexpr std::array Abilities =
{
    FAbility{EPicks::Warrior, HSA_LEADERSHIP, HSA_LEADERSHIP2},
    FAbility{EPicks::Warrior, HSA_LEGENDARY, HSA_LEGENDARY2},
    FAbility{EPicks::Warrior, HSA_ARMSMASTER, HSA_ARMSMASTER2},
    FAbility{EPicks::Warrior, HSA_BLADEMASTER, HSA_BLADEMASTER2},
    FAbility{EPicks::Warrior, HSA_MIGHT, HSA_MIGHT2},
    FAbility{EPicks::Warrior, HSA_CONSTITUTION, HSA_CONSTITUTION2},
    FAbility{EPicks::Mage, HSA_ARCANE_POWER, HSA_ARCANE_POWER2},
    FAbility{EPicks::Mage, HSA_PRAYERMASTER, HSA_PRAYERMASTER2},
    FAbility{EPicks::Mage, 0, 0},   // casting skill
    FAbility{EPicks::Any, HSA_NOBLE, 0},
    FAbility{EPicks::Any, HSA_CHARMED, 0},
    FAbility{EPicks::Any, HSA_LUCKY, 0},
    FAbility{EPicks::Warrior, HSA_AGILITY, HSA_AGILITY2},
    FAbility{EPicks::Mage, HSA_SAGE, HSA_SAGE2}
};


class FTalentRoll
{
public:
    FTalentRoll(EUnitType InType, const FHeroTypeInfo & HeroType, const FUnitTypeInfo & InUnitType)
        : Type(InType)
        , UnitType(InUnitType)
        , Picks(HeroType.Picks)
        , PicksLeft(HeroType.PickCount)
        , Talents{HeroType.Abilities, HeroType.CastingSkill}
    {
    }

    FHeroTalents Run(IRandom & Random)
    {
        while(PicksLeft > 0)
        {
            const size_t Rolled = static_cast<size_t>(Random.Roll(static_cast<int>(Abilities.size())) - 1);
            TryToPick(Abilities[Rolled]);
            // Original bug: Lucky goes on into the ability after it, Agility, also when the hero is lucky already.
            if((Abilities[Rolled].Normal == HSA_LUCKY) && (PicksLeft > 0))
            {
                TryToPick(Abilities[Rolled + 1]);
            }
        }
        return Talents;
    }

private:
    bool Has(uint32_t Ability) const { return (Talents.Abilities & Ability) != 0; }

    bool IsAllowed(const FAbility & Ability) const
    {
        const bool bFits = (Ability.Picks == EPicks::Any) || (Picks == EPicks::Any) || (Ability.Picks == Picks);
        switch(Ability.Normal)
        {
            case HSA_NOBLE:
                return bFits && (Type != EUnitType::HeroChosen);
            case HSA_CHARMED:
                return bFits && ((UnitType.Immunities & USA_IMMUNITY_MAGIC) == 0);
            case HSA_ARCANE_POWER:
                // Original bug: meant for the Elven Archer
                return bFits && (Type != EUnitType::HeroKnight);
            default:
                return bFits;
        }
    }

    // Original bug: leaves out those who throw lightning, the Warlock and the Chaos Warrior.
    bool CanHaveSuperArcanePower() const
    {
        return (UnitType.RangedType >= FirstSuperArcaneRangedType) && (UnitType.RangedType <= LastSuperArcaneRangedType);
    }

    void TryToPick(const FAbility & Ability)
    {
        if(!IsAllowed(Ability))
        {
            return;
        }
        if(Ability.Normal == 0)
        {
            Talents.CastingSkill++;
        }
        else if(!Has(Ability.Normal) && !Has(Ability.Super))
        {
            Talents.Abilities |= Ability.Normal;
        }
        else if(Has(Ability.Super) || (Ability.Super == 0))
        {
            return;
        }
        else if((Ability.Normal != HSA_ARCANE_POWER) || CanHaveSuperArcanePower())
        {
            Talents.Abilities ^= (Ability.Normal | Ability.Super);
        }
        // The pick is also lost for a second Arcane Power of those who can not have the super one.
        PicksLeft--;
    }

    const EUnitType Type;
    const FUnitTypeInfo & UnitType;
    const EPicks Picks;
    int PicksLeft;
    FHeroTalents Talents;
};

} // namespace


FHeroTalents RollHeroTalents(EUnitType Type, const FHeroTypeInfo & HeroType, const FUnitTypeInfo & UnitType, IRandom & Random)
{
    return FTalentRoll(Type, HeroType, UnitType).Run(Random);
}
