#include "AttackRoll.h"

#include "AttackRules.h"
#include "BattleHelpers.h"
#include "DamageRules.h"
#include "StrikeRoll.h"
#include "Walls.h"

namespace
{

constexpr int NoShotDamage = -5;
constexpr int ManaForSecondShot = 3;
constexpr int ManaToShootTwice = 6;
constexpr size_t MisreadUnit = 3;       // see PaysForSecondShot()


bool IsHasted(const FBattleUnit & Unit)
{
    return Has(Unit.Effects, bue_Haste);
}


bool IsAsleep(const FBattleUnit & Unit)
{
    return Has(Unit.Effects, bue_Black_Sleep);
}


bool HasGaze(const FBattleUnit & Unit)
{
    return Unit.Values.RangedType >= srat_StoneGaze;
}


bool CausesFear(const FBattleUnit & Unit)
{
    return Has(Unit.Values.SpellAbilities, USA_CAUSEFEAR) || Has(Unit.GetAllEnchantments(), UE_CLOAK_OF_FEAR);
}

} // namespace


UAttackRoll::UAttackRoll(const FBattleTables & InTables, IRandom & InRandom, FBattleState & InState, size_t InAttacker, size_t InDefender)
    : Tables(InTables)
    , Random(InRandom)
    , State(InState)
    , AttackerIndex(InAttacker)
    , DefenderIndex(InDefender)
    , Attacker(InState.Units[InAttacker])
    , Defender(InState.Units[InDefender])
{
}


FDamage UAttackRoll::Roll(const FStrike & Order)
{
    return UStrikeRoll(Tables, Random, State, Order).Run();
}


FAttackResult UAttackRoll::Shoot()
{
    if((Attacker.Values.Ranged <= 0) || (AttackRules::GetShotObstacle(State, AttackerIndex, DefenderIndex) != EShotObstacle::None))
    {
        Result.Defender = {NoShotDamage, NoShotDamage, NoShotDamage};
        return Result;
    }
    RollShot();
    if(IsHasted(Attacker) && PaysForSecondShot())
    {
        RollShot();
    }
    return Result;
}


void UAttackRoll::RollShot()
{
    AddTo(Result.Defender, Roll({AttackerIndex, DefenderIndex, Attacker.Figures, EStrikeKind::Shot, false}));
}


bool UAttackRoll::PaysForSecondShot()
{
    // Original bug: looks at the fourth unit of the battle instead of the attacker.
    const bool bIsMagic = (State.Units.size() > MisreadUnit) && IsMagicShooter(State.Units[MisreadUnit]);
    if(bIsMagic || IsCaster(Attacker))
    {
        if(Attacker.Mana <= ManaToShootTwice)
        {
            return false;
        }
        Attacker.Mana -= ManaForSecondShot;
        return true;
    }
    if(Attacker.Ammo <= 1)
    {
        return false;
    }
    Attacker.Ammo--;
    return true;
}


FAttackResult UAttackRoll::Strike()
{
    if(Attacker.Values.RangedType >= srat_Thrown)
    {
        RollThrowsAndBreath();
    }
    if(!IsAsleep(Defender) && HasGaze(Defender))
    {
        RollGazeBack();
    }
    RollWallOfFire(State.Field, Attacker, Tables, Random);
    if(Attacker.State == EBattleUnitState::Active)
    {
        RollMelee();
    }
    return Result;
}


void UAttackRoll::RollThrowsAndBreath()
{
    AddTo(Result.Defender, Roll({AttackerIndex, DefenderIndex, Attacker.Figures, EStrikeKind::ThrownOrBreath, false}));
    if(IsHasted(Attacker) && !HasGaze(Attacker))
    {
        AddTo(Result.Defender, Roll({AttackerIndex, DefenderIndex, Attacker.Figures, EStrikeKind::ThrownOrBreath, false}));
    }
}


void UAttackRoll::RollGazeBack()
{
    AddTo(Result.Attacker, Roll({DefenderIndex, AttackerIndex, CountDefendersLeft(), EStrikeKind::ThrownOrBreath, true}));
    GazeDamage = Result.Attacker.GetTotal();
}


void UAttackRoll::RollMelee()
{
    const bool bStrikesFirst = Has(Attacker.Values.Attributes, Att_1stStrike) && !Has(Defender.Values.Abilities, UA_NEGATEFIRSTSTRIKE);
    if(bStrikesFirst)
    {
        RollFirstStrike();
    }
    if(!IsAsleep(Defender))
    {
        RollStrikeBack();
    }
    if(!bStrikesFirst)
    {
        RollNormalStrike();
    }
    if(IsHasted(Attacker))
    {
        RollStrike();
    }
}


void UAttackRoll::RollStrike()
{
    AddTo(Result.Defender, Roll({AttackerIndex, DefenderIndex, Attacker.Figures - MissingFigures, EStrikeKind::Melee, false}));
}


// Original bug: here and below, the defenders who are afraid also hold back as many attackers.
void UAttackRoll::RollFirstStrike()
{
    // Original bug: each kind of damage is rounded down, and the wound of the front figure is forgotten.
    const FDamage & Taken = Result.Attacker;
    const int Hits = GetSafeHits(Attacker);
    MissingFigures = RollFear() + (Taken.Normal / Hits) + (Taken.Drained / Hits) + (Taken.Irreversible / Hits);
    RollStrike();
}


void UAttackRoll::RollNormalStrike()
{
    // Only what a gaze did. Striking back happens at the same time.
    const int Taken = GazeDamage + Attacker.FrontDamage;
    MissingFigures = RollFear() + (Taken / GetSafeHits(Attacker));
    RollStrike();
}


void UAttackRoll::RollStrikeBack()
{
    const int Left = CountDefendersLeft();
    const int Striking = Left - RollFear();
    const FStrike StrikeBack{DefenderIndex, AttackerIndex, Striking, EStrikeKind::Melee, true};
    AddTo(Result.Attacker, Roll(StrikeBack));
    if(IsHasted(Defender))
    {
        AddTo(Result.Attacker, Roll(StrikeBack));
    }
}


int UAttackRoll::CountDefendersLeft() const
{
    const int Damage = Result.Defender.GetTotal() + Defender.FrontDamage;
    return (Damage > 0) ? (Defender.Figures - (Damage / GetSafeHits(Defender))) : Defender.Figures;
}


// How many defenders do not dare to strike. Original bug: attackers are never afraid.
int UAttackRoll::RollFear()
{
    if(!CausesFear(Attacker) || Has(Defender.Values.Immunities, USA_IMMUNITY_DEATH))
    {
        return 0;
    }
    int Afraid = 0;
    for(int Figure = 0; Figure < Defender.Figures; Figure++)
    {
        Afraid += (DamageRules::RollResistance(Defender, 0, sbr_Death, Random) > 0) ? 1 : 0;
    }
    return Afraid;
}
