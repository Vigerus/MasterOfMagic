#include "StrikeRoll.h"

#include <algorithm>
#include <cstdlib>

#include "BattleDice.h"
#include "BattleHelpers.h"
#include "RandomGenerator.h"
#include "Walls.h"

namespace
{

constexpr int ImmolationStrength = 4;
constexpr int InvulnerabilityDefense = 2;       // damage it always takes off
constexpr int IntactWallDefense = 3;
constexpr int BrokenWallDefense = 1;
constexpr int SquaresPerDistancePenalty = 3;


int GetRealmOfRace(ERace Race)
{
    if(Race < ERace::Arcane)
    {
        return sbr_NONE;
    }
    return (Race == ERace::Arcane) ? sbr_Arcane : (ToIndex(Race) - ToIndex(ERace::Nature));
}


int GetRealmOfRangedType(int RangedType)
{
    switch(RangedType)
    {
        case rat_Lightning:
        case rat_Fireball:
        case rat_Deathbolt:
        case rat_Drow:
        case srat_FireBreath:
        case srat_Lightning:
        case srat_MultiGaze:
            return sbr_Chaos;
        case rat_Sorcery:
            return sbr_Sorcery;
        case rat_Icebolt:
        case rat_Pr_Shaman:
        case rat_Sprite:
        case rat_Nat_Bolt:
        case srat_StoneGaze:
            return sbr_Nature;
        case srat_DeathGaze:
            return sbr_Death;
        default:
            return sbr_NONE;
    }
}

} // namespace


UStrikeRoll::UStrikeRoll(const FBattleTables & InTables, IRandom & InRandom, FBattleState & InState, const FStrike & InStrike)
    : Tables(InTables)
    , Random(InRandom)
    , State(InState)
    , Strike(InStrike)
    , Striker(InState.Units[InStrike.Striker])
    , Target(InState.Units[InStrike.Target])
    , ToHit(Striker.Values.ToHit)
    , ToBlock(Target.Values.ToBlock)
    , SpecialPenalty(-std::abs(Striker.Values.SpecialStrength))
    , AlwaysBlocked(Has(Target.GetAllEnchantments(), UE_INVULNERABILITY) ? InvulnerabilityDefense : 0)
    , TargetHits(GetSafeHits(Target))
    , FrontDamage(Target.FrontDamage)
    , bIsImmuneToMagic(Has(Target.Values.Immunities, USA_IMMUNITY_MAGIC))
    , bCreatesUndead(Has(Striker.Values.Abilities, UA_CREATEUNDEAD) && !bIsImmuneToMagic)
{
    if(Strike.Kind == EStrikeKind::Melee)
    {
        AddMelee();
    }
    else
    {
        AddRanged();
    }
    Attack.Attributes |= Striker.Values.Attributes | AddedAttributes;
    Attack.Immunities = GetHelpfulImmunities();
    bIgnoresDefense = Has(Attack.Attributes, Att_DoomDmg) || Has(Target.Effects, bue_Black_Sleep);
    ToBlock -= Has(Attack.Attributes, Att_EldrWeap) ? 1 : 0;

    const bool bIsInvisible = Has(Target.GetAllEnchantments(), UE_INVISIBILITY) || Has(Target.Values.Abilities, UA_INVISIBILITY);
    if(bIsInvisible && !Has(Striker.Values.Immunities, USA_IMMUNITY_ILLUSION))
    {
        ToHit--;
    }
    if(Strike.bIsStrikingBack)
    {
        ToHit -= Striker.AttackCount / 2;
    }
}


void UStrikeRoll::AddMelee()
{
    Attack.Type = rat_NONE;
    Attack.Realm = GetRealmOfRace(Striker.Values.Race);
    AddedAttributes = Striker.Values.MeleeAttributes;
    Strength = Striker.Values.Melee;
    // Original bug: the bonus to block counts here and again when the target blocks.
    ToHit += Striker.Values.MeleeToHit - Target.Values.ToBlock;
}


void UStrikeRoll::AddRanged()
{
    Attack.Type = Striker.Values.RangedType;
    // A shot without a type counts as one with the body.
    Attack.Realm = (Attack.Type == rat_NONE) ? GetRealmOfRace(Striker.Values.Race) : GetRealmOfRangedType(Attack.Type);
    AddedAttributes = Striker.Values.RangedAttributes;
    Strength = Striker.Values.Ranged;
    if(Attack.Type == srat_Lightning)
    {
        Attack.Attributes |= Att_ArmorPrc;
    }
    if(Attack.Type == srat_MultiGaze)
    {
        Attack.Attributes |= Att_DoomDmg;
    }
    // Original bug: the bonus to hit does not count for thrown weapons and breath.
    if(Strike.Kind == EStrikeKind::Shot)
    {
        if(IsShooter(Striker))
        {
            ToHit += Striker.Values.RangedToHit - GetDistancePenalty();
        }
        else
        {
            Strength = 0;
        }
    }
}


int UStrikeRoll::GetDistancePenalty() const
{
    if(IsMagicShooter(Striker))
    {
        return 0;
    }
    const int Penalty = GetDistance(Striker.Square, Target.Square) / SquaresPerDistancePenalty;
    return Has(Striker.Values.Abilities, UA_LONGRANGE) ? std::min(Penalty, 1) : Penalty;
}


uint32_t UStrikeRoll::GetHelpfulImmunities() const
{
    uint32_t Immunities = Has(Striker.Values.Attributes | AddedAttributes, Att_Illusion) ? USA_IMMUNITY_ILLUSION : 0;
    // Original bug: thrown weapons never count as normal ones.
    const bool bIsWeapon = (Strike.Kind == EStrikeKind::Melee) || (GetRangedGroup(Striker) < rag_Magic);
    if(bIsWeapon && (Striker.Values.WeaponBonus == 0))
    {
        Immunities |= USA_IMMUNITY_WEAPON;
    }
    if(Strike.Kind == EStrikeKind::Melee)
    {
        return Immunities;
    }
    if(GetRangedGroup(Striker) == rag_Missile)
    {
        Immunities |= USA_IMMUNITY_MISSILES;
    }
    if(IsMagicShooter(Striker))
    {
        Immunities |= USA_IMMUNITY_MAGIC;
    }
    if(Striker.Values.RangedType == srat_FireBreath)
    {
        Immunities |= USA_IMMUNITY_FIRE;
    }
    return Immunities;
}


int UStrikeRoll::GetWallDefense() const
{
    if(!State.Field.bHasWalls || !FBattleField::IsInTown(Target.Square) || FBattleField::IsInTown(Striker.Square))
    {
        return 0;
    }
    // Original bug: also in the middle of the town, where no wall ever was.
    return HasIntactWall(State.Field, Target.Square) ? IntactWallDefense : BrokenWallDefense;
}


bool UStrikeRoll::CanReach() const
{
    if((Strike.Kind != EStrikeKind::Melee) || Strike.bIsStrikingBack || !Has(Target.Values.MoveFlags, MV_FLYING))
    {
        return true;
    }
    return Has(Striker.Values.MoveFlags, MV_FLYING) || (Striker.Values.RangedType >= srat_Thrown);
}


// Original bug: it depends on what the target can see, not on the striker.
bool UStrikeRoll::IsTargetBlurred() const
{
    return (State.GetSide(State.GetSideOf(Target)).Get(EBattleEnchantment::Blur) > 0) && !Has(Target.Values.Immunities, USA_IMMUNITY_ILLUSION);
}


FDamage UStrikeRoll::Run()
{
    if((Strike.Figures <= 0) || !CanReach())
    {
        return {};
    }
    FDamage Special = RollImmolationAndGazes();
    // Original bug: without strength the damage of gazes and Immolation is lost, and there are no touches.
    if(Strength <= 0)
    {
        return {};
    }
    Defense = DamageRules::GetDefense(Target, Attack) + GetWallDefense();

    FDamage Total;
    for(int Figure = 0; Figure < Strike.Figures; Figure++)
    {
        AddTo(Special, RollTouches());
        const int MainDamage = RollMainDamage();
        AddMainDamage(Special, RollPoison());
        AddMainDamage(Total, SpreadOverFigures(MainDamage, Special.GetTotal()));
        AddTo(Total, Special);
        Special = {};
    }
    return Total;
}


FDamage UStrikeRoll::RollImmolationAndGazes()
{
    FDamage Damage;
    if(bIsImmuneToMagic)
    {
        return Damage;
    }
    // Original bug: Immolation also burns those who are shot at.
    if(Has(Striker.Values.SpellAbilities, USA_IMMOLATION))
    {
        Damage.Normal += DamageRules::RollSpell(Target, ESpell::Fireball, ImmolationStrength, Tables, Random);
    }
    const bool bHasAllGazes = (Attack.Type == srat_MultiGaze);
    if((bHasAllGazes || (Attack.Type == srat_StoneGaze)) && !Has(Target.Values.Immunities, USA_IMMUNITY_STONING))
    {
        Damage.Irreversible += CountFiguresThatFail(SpecialPenalty, sbr_Nature) * TargetHits;
    }
    if((bHasAllGazes || (Attack.Type == srat_DeathGaze)) && !Has(Target.Values.Immunities, USA_IMMUNITY_DEATH))
    {
        Damage.Normal += CountFiguresThatFail(SpecialPenalty, sbr_Death) * TargetHits;
    }
    return Damage;
}


// Of one figure. Each one kills a figure of the target, or not.
FDamage UStrikeRoll::RollTouches()
{
    FDamage Damage;
    if(bIsImmuneToMagic)
    {
        return Damage;
    }
    const auto RollTouch = [this](int Penalty, int Realm) { return FailsToResist(Penalty, Realm) ? TargetHits : 0; };
    const bool bFearsDeath = !Has(Target.Values.Immunities, USA_IMMUNITY_DEATH);

    const bool bIsEvil = (Target.Values.Race == ERace::Chaos) || (Target.Values.Race == ERace::Death);
    if(Has(Attack.Attributes, Att_DsplEvil) && bIsEvil)
    {
        Damage.Irreversible += RollTouch(Has(Target.Source.Mutations, UM_UNDEAD) ? -9 : -4, sbr_Life);
    }
    if(Has(Attack.Attributes, Att_StnTouch) && !Has(Target.Values.Immunities, USA_IMMUNITY_STONING))
    {
        Damage.Irreversible += RollTouch(SpecialPenalty - (Has(AddedAttributes, Att_StnTouch) ? 1 : 0), sbr_Nature);
    }
    if(Has(Attack.Attributes, Att_DthTouch) && bFearsDeath)
    {
        Damage.Normal += RollTouch(SpecialPenalty - (Has(AddedAttributes, Att_DthTouch) ? 3 : 0), sbr_Death);
    }
    if(Has(Attack.Attributes, Att_LifeSteal) && bFearsDeath)
    {
        RollLifeStealing(Damage);
    }
    if(Has(Attack.Attributes, Att_Destruct))
    {
        Damage.Irreversible += RollTouch(0, sbr_Chaos);
    }
    return Damage;
}


void UStrikeRoll::RollLifeStealing(FDamage & Damage)
{
    const int Stolen = DamageRules::RollResistance(Target, SpecialPenalty, sbr_Death, Random);
    Damage.Drained += Stolen;
    DamageRules::Heal(State, Strike.Striker, Stolen, true, Tables);
}


int UStrikeRoll::RollPoison()
{
    if(!Has(Striker.Values.Attributes, Att_Poison) || Has(Target.Values.Immunities, USA_IMMUNITY_POISON))
    {
        return 0;
    }
    int Damage = 0;
    for(int Dose = 0; Dose < Striker.Values.PoisonStrength; Dose++)
    {
        Damage += FailsToResist(0, sbr_NONE) ? 1 : 0;
    }
    return Damage;
}


int UStrikeRoll::RollMainDamage()
{
    if(bIgnoresDefense)
    {
        return Has(AddedAttributes, Att_DoomDmg) ? (Strength / 2) : Strength;
    }
    int Hits = RollHits(Random, Strength, ToHit);
    if(IsTargetBlurred())
    {
        Hits = RollBlur(Hits);
    }
    return std::max(Hits - RollBlocked(), 0);
}


// Original bug: each hit that misses also takes away a roll.
int UStrikeRoll::RollBlur(int Hits)
{
    for(int RollCount = 0; RollCount < Hits; RollCount++)
    {
        if(Random.Roll(10) == 10)
        {
            Hits--;
        }
    }
    return Hits;
}


int UStrikeRoll::RollBlocked()
{
    return RollBlocks(Random, Defense, ToBlock) + AlwaysBlocked;
}


// How much of the main damage counts, and what the front figure has afterwards.
int UStrikeRoll::SpreadOverFigures(int MainDamage, int SpecialDamage)
{
    int Counted = 0;
    int Left = MainDamage;
    int Front = SpecialDamage + FrontDamage;
    while(Front + Left >= TargetHits)
    {
        if(Left < TargetHits)
        {
            Counted += Left;
            Front -= TargetHits - Left;
            Left = 0;
        }
        else
        {
            Counted += TargetHits;
            Left = bIgnoresDefense ? (Left - TargetHits) : RollRest();
        }
    }
    FrontDamage = Front + Left;
    return Counted + Left;
}


// Original bug: what is left after a figure died is not reduced by what the next one blocks, but replaced by it. So a good defense makes it worse.
int UStrikeRoll::RollRest()
{
    return std::max(RollBlocks(Random, Defense, ToBlock) - AlwaysBlocked, 0);
}


bool UStrikeRoll::FailsToResist(int Modifier, int Realm)
{
    return DamageRules::RollResistance(Target, Modifier, Realm, Random) > 0;
}


int UStrikeRoll::CountFiguresThatFail(int Modifier, int Realm)
{
    int Count = 0;
    for(int Figure = 0; Figure < Target.Figures; Figure++)
    {
        Count += FailsToResist(Modifier, Realm) ? 1 : 0;
    }
    return Count;
}


// Original bug: also a target that is immune to death can be drained.
void UStrikeRoll::AddMainDamage(FDamage & Damage, int Amount) const
{
    (bCreatesUndead ? Damage.Drained : Damage.Normal) += Amount;
}
