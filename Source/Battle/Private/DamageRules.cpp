#include "DamageRules.h"

#include <algorithm>
#include <cstdlib>

#include "BattleDice.h"
#include "BattleHelpers.h"
#include "BattleValues.h"
#include "RandomGenerator.h"

namespace
{

constexpr int FullImmunity = 30;            // resistance
constexpr int FullDefense = 50;
constexpr int WeaponImmunityDefense = 10;
constexpr int InvulnerabilityDefense = 2;   // damage it always takes off
constexpr int MaxDamage = 200;              // that is remembered, for each kind


bool IsChaosOrDeath(int Realm)
{
    return (Realm == sbr_Chaos) || (Realm == sbr_Death);
}


bool IsElemental(int Realm)
{
    return (Realm == sbr_Chaos) || (Realm == sbr_Nature);
}


int GetElementalProtection(uint32_t Enchantments)
{
    if(Has(Enchantments, UE_ELEMENTAL_ARMOR))
    {
        return 10;
    }
    return Has(Enchantments, UE_RESIST_ELEMENTS) ? 3 : 0;
}


// The kind of damage that is the most decides what is left of the unit.
EBattleUnitState GetStateOfDead(const FBattleUnit & Unit)
{
    const FDamage & Damage = Unit.Damage;
    if((Damage.Irreversible >= Damage.Drained) && (Damage.Irreversible >= Damage.Normal))
    {
        return EBattleUnitState::Gone;
    }
    if(Damage.Drained >= Damage.Normal)
    {
        return Unit.Source.bIsSummoned ? EBattleUnitState::Gone : EBattleUnitState::Drained;
    }
    return EBattleUnitState::Dead;
}


// The damage of one spell to one unit, which can be several attacks one after the other
class USpellDamageRoll
{
public:
    USpellDamageRoll(const FBattleUnit & Unit, const FAttackKind & Attack, int InDefense, int InStrength, IRandom & InRandom)
        : Random(InRandom)
        , Defense(InDefense)
        , ToBlock(Unit.Values.ToBlock - (Has(Attack.Attributes, Att_EldrWeap) ? 1 : 0))
        , AlwaysBlocked(Has(Unit.GetAllEnchantments(), UE_INVULNERABILITY) ? InvulnerabilityDefense : 0)
        , Hits(GetSafeHits(Unit))
        , bHitsEachFigure(Has(Attack.Attributes, Att_AREAFLAG))
        , bKillsOnlyOne(bHitsEachFigure || Has(Attack.Attributes, Att_DMGLIMIT))
        , bGetsWeaker(Has(Attack.Attributes, Att_WarpLghtn))
        , bIgnoresDefense(Has(Attack.Attributes, Att_DoomDmg) || Has(Unit.Effects, bue_Black_Sleep))
        , Figures(Unit.Figures)
        , OldFrontDamage(Unit.FrontDamage)
        , Strength(InStrength)
        , FrontDamage(Unit.FrontDamage)
    {
    }

    int Run()
    {
        const int AttackCount = bHitsEachFigure ? Figures : (bGetsWeaker ? Strength : 1);
        int Total = 0;
        for(int Attack = 0; Attack < AttackCount; Attack++)
        {
            Total += SpreadOverFigures(AddFrontDamage(RollAttack(), Attack == 0));
            Strength -= bGetsWeaker ? 1 : 0;
        }
        return std::max(Total - OldFrontDamage, 0);
    }

private:
    int RollAttack()
    {
        if(bIgnoresDefense)
        {
            return Strength;
        }
        const int Dealt = RollHits(Random, Strength, 0);
        return std::max(Dealt - RollBlocked(), 0);
    }

    int RollBlocked() { return RollBlocks(Random, Defense, ToBlock) + AlwaysBlocked; }

    // The first attack continues what the front figure has already. A negative number, see SetDamage(), first has to be used up.
    int AddFrontDamage(int Damage, bool bIsFirst)
    {
        if(bIsFirst && (FrontDamage >= 0))
        {
            Damage += FrontDamage;
            FrontDamage = 0;
        }
        else if(FrontDamage < 0)
        {
            FrontDamage += Damage;
            Damage = std::max(FrontDamage, 0);
            FrontDamage = std::min(FrontDamage, 0);
        }
        return Damage;
    }

    // Each figure that dies takes as much as it has, and the next one blocks again.
    int SpreadOverFigures(int Damage)
    {
        if(bKillsOnlyOne)
        {
            return std::min(Damage, Hits);
        }
        int Killed = 0;
        while(Damage > Hits)
        {
            Killed++;
            Damage -= Hits;
            Damage -= bIgnoresDefense ? 0 : RollBlocked();
        }
        return std::max(Damage, 0) + (Killed * Hits);
    }

    IRandom & Random;
    const int Defense;
    const int ToBlock;
    const int AlwaysBlocked;
    const int Hits;
    const bool bHitsEachFigure;
    const bool bKillsOnlyOne;
    const bool bGetsWeaker;
    const bool bIgnoresDefense;
    const int Figures;
    const int OldFrontDamage;
    int Strength;
    int FrontDamage;
};

} // namespace


int DamageRules::GetResistance(const FBattleUnit & Unit, int Realm)
{
    const uint32_t Enchantments = Unit.GetAllEnchantments();
    const bool bIsMagic = (Realm >= sbr_Nature);

    int Resistance = Unit.Values.Resistance;
    if(Unit.Source.Hero && Has(Unit.Source.Hero->Abilities, HSA_CHARMED))
    {
        Resistance += FullImmunity;
    }
    if(bIsMagic)
    {
        Resistance += Has(Unit.Values.Immunities, USA_IMMUNITY_MAGIC) ? FullImmunity : 0;
        Resistance += Has(Enchantments, UE_RESIST_MAGIC) ? 5 : 0;
    }
    if(IsChaosOrDeath(Realm))
    {
        Resistance += Has(Enchantments, UE_RIGHTEOUSNESS) ? FullImmunity : 0;
        Resistance += Has(Enchantments, UE_BLESS) ? 3 : 0;
    }
    if(IsElemental(Realm))
    {
        Resistance += GetElementalProtection(Enchantments);
    }
    return Resistance;
}


int DamageRules::RollResistance(const FBattleUnit & Unit, int Modifier, int Realm, IRandom & Random)
{
    const int Resistance = GetResistance(Unit, Realm) + Modifier;
    return std::max(Random.Roll(10) - Resistance, 0);
}


int DamageRules::GetDefense(const FBattleUnit & Unit, const FAttackKind & Attack)
{
    const uint32_t Immunities = Unit.Values.Immunities;
    if(Has(Attack.Immunities & ~Immunities, USA_IMMUNITY_ILLUSION))
    {
        return 0;
    }

    const bool bIsMelee = (Attack.Type == rat_NONE);
    const uint32_t Enchantments = Unit.GetAllEnchantments();
    int Defense = Unit.Values.Defense;
    Defense += (!bIsMelee && Has(Unit.Values.Abilities, UA_LARGESHIELD)) ? 2 : 0;
    Defense += (IsChaosOrDeath(Attack.Realm) && Has(Enchantments, UE_BLESS)) ? 3 : 0;
    Defense += (!bIsMelee && IsElemental(Attack.Realm)) ? GetElementalProtection(Enchantments) : 0;
    if(Has(Attack.Attributes, Att_ArmorPrc))
    {
        Defense /= 2;
    }

    // Original bug: Righteousness from an item does not count.
    const bool bIsRighteous = Has(Unit.Source.Enchantments | Unit.Enchantments, UE_RIGHTEOUSNESS);
    const uint32_t Matching = Attack.Immunities & Immunities;
    const bool bHasWeaponImmunity = Has(Matching, USA_IMMUNITY_WEAPON);
    if(!bIsMelee)
    {
        const bool bIsImmuneToRealm = (Has(Immunities, USA_IMMUNITY_MAGIC) && (Attack.Realm != sbr_NONE)) || (bIsRighteous && IsChaosOrDeath(Attack.Realm));
        // Original bug: Weapon Immunity replaces a better immunity.
        const bool bIsImmuneToKind = Has(Matching, ~static_cast<uint32_t>(USA_IMMUNITY_ILLUSION)) && !bHasWeaponImmunity;
        if(bIsImmuneToRealm || bIsImmuneToKind)
        {
            return FullDefense;
        }
    }
    return bHasWeaponImmunity ? std::max(Defense, WeaponImmunityDefense) : Defense;
}


int DamageRules::RollSpell(const FBattleUnit & Unit, ESpell Spell, int Strength, const FBattleTables & Tables, IRandom & Random)
{
    const FSpellInfo & Info = Tables.Spells[static_cast<size_t>(ToIndex(Spell))];
    const bool bIsRighteous = Has(Unit.GetAllEnchantments(), UE_RIGHTEOUSNESS);
    if((bIsRighteous && IsChaosOrDeath(Info.Realm)) || Has(Unit.Values.Immunities, USA_IMMUNITY_MAGIC))
    {
        return 0;
    }
    const FAttackKind Attack{rat_Nat_Bolt, Info.Realm, Info.Immunities, Info.AttackAttributes};
    return USpellDamageRoll(Unit, Attack, GetDefense(Unit, Attack), (Strength > 0) ? Strength : Info.Strength, Random).Run();
}


void DamageRules::Apply(FBattleUnit & Unit, const FDamage & Damage)
{
    if((Damage.GetTotal() <= 0) || (Unit.State != EBattleUnitState::Active))
    {
        return;
    }
    const auto Add = [](int Old, int New) { return ToUnsignedByte(std::min(Old + New, MaxDamage)); };
    Unit.Damage = {Add(Unit.Damage.Normal, Damage.Normal), Add(Unit.Damage.Drained, Damage.Drained), Add(Unit.Damage.Irreversible, Damage.Irreversible)};

    const int Total = Damage.GetTotal() + Unit.FrontDamage;
    if(Total > 0)
    {
        const int Hits = GetSafeHits(Unit);
        Unit.Figures -= std::min(Total / Hits, Unit.Figures);
        Unit.FrontDamage = Total % Hits;
    }
    if(Unit.Figures <= 0)
    {
        Unit.Figures = 0;
        Unit.State = GetStateOfDead(Unit);
    }
}


void DamageRules::Heal(FBattleState & State, size_t Unit, int Amount, bool bIsStolenLife, const FBattleTables & Tables)
{
    FBattleUnit & Healed = State.Units[Unit];
    FDamage & Damage = Healed.Damage;
    const int Curable = Damage.Normal + Damage.Drained;
    // Original bug: stolen life also heals damage that is irreversible.
    const int Healing = bIsStolenLife ? Amount : std::min(Amount, Curable);
    const int NormalLeft = Damage.Normal - Healing;
    Damage.Drained = ToUnsignedByte((NormalLeft < 0) ? std::max(Damage.Drained + NormalLeft, 0) : Damage.Drained);
    Damage.Normal = ToUnsignedByte(std::max(NormalLeft, 0));

    // Below 0 it brings back figures, and the last one can still be wounded.
    const int MaxFigures = Tables.GetInfo(Healed).Figures;
    int Balance = ToSignedByte(Healed.FrontDamage - Healing);
    Healed.FrontDamage = std::max(Balance, 0);
    if(Balance >= 0)
    {
        Balance = 0;
    }
    else
    {
        while((Balance < 0) && (Healed.Figures < MaxFigures))
        {
            Healed.Figures++;
            Balance += Healed.Values.Hits;
        }
        Healed.FrontDamage = ToSignedByte(std::max(Balance, 0));
    }

    // Original bug: the wound of a figure that came back also counts as life that is left over.
    const int Surplus = (!bIsStolenLife && (Balance < 0)) ? 0 : std::abs(Balance);
    if(Surplus >= MaxFigures)
    {
        Healed.ExtraHits = ToSignedByte(Healed.ExtraHits + (Surplus / MaxFigures));
    }
    BattleValues::UpdateUnit(State, Unit, Tables);
}
