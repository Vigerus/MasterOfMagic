#include "RoundRules.h"

#include <algorithm>

#include "BattleHelpers.h"
#include "BattleValues.h"
#include "DamageRules.h"
#include "RandomGenerator.h"

namespace
{

constexpr int MaxRound = 50;
constexpr int LeakedMana = 5;
constexpr int ManaForShot = 3;
constexpr int MaxLightningAttempts = 30;
constexpr size_t MaxWrackedFigures = 36;
constexpr int EntangleMoves = 2;


bool IsActive(const FBattleUnit & Unit)
{
    return Unit.State == EBattleUnitState::Active;
}


bool IsUnder(const FBattleState & State, EBattleSide Victim, EBattleEnchantment Enchantment)
{
    return State.GetSide(GetOther(Victim)).Get(Enchantment) != 0;
}


// Original bug: meant for Magic Immunity, but it asks for Wraith Form.
bool IsSparedByStorm(const FBattleUnit & Unit)
{
    return Has(Unit.GetAllEnchantments(), UE_WRAITH_FORM);
}


void LeakManaOf(FBattleUnit & Unit)
{
    Unit.Mana = std::max(Unit.Mana - LeakedMana, 0);
    if(!IsMagicShooter(Unit))
    {
        return;
    }
    Unit.Ammo -= (Unit.Ammo > 0) ? 1 : 0;
    if((Unit.Ammo == 0) && (Unit.Mana < ManaForShot))
    {
        Unit.Values.RangedType = rat_UNDEF;
        Unit.Values.Ranged = 0;
    }
}


void Entangle(FBattleUnit & Unit)
{
    Unit.MovesLeft = std::max(Unit.MovesLeft - ((Unit.MovesLeft > 0) ? EntangleMoves : 0), 0);
}


// Original bug: magic shots do not help against a web.
int GetStrengthAgainstWeb(const FBattleUnit & Unit)
{
    const FBattleValues & Values = Unit.Values;
    if(GetRangedGroup(Unit) == rag_Missile)
    {
        return std::max(Values.Melee, Values.Ranged);
    }
    return (Values.RangedType > srat_Thrown) ? (Values.Melee + Values.Ranged) : Values.Melee;
}


void TearWeb(FBattleUnit & Unit)
{
    if(Unit.WebHits <= 0)
    {
        return;
    }
    Unit.WebHits = std::max(ToSignedByte(Unit.WebHits - GetStrengthAgainstWeb(Unit)), 0);
    if(Unit.WebHits > 0)
    {
        Unit.MovesLeft = 0;
    }
}


void Confuse(FBattleState & State, FBattleUnit & Unit, IRandom & Random)
{
    Unit.Confusion = 0;
    if(!Has(Unit.Effects, bue_Confusion))
    {
        return;
    }
    switch(Random.Roll(4))
    {
        case 1:
            Unit.MovesLeft = 0;
            break;
        case 2:
            Unit.Confusion = 1;
            break;
        case 3:
            // Original bug: nobody gives it back when it is over.
            Unit.Confusion = 2;
            Unit.Controller = State.GetSide(GetOther(State.GetSideOf(Unit))).Wizard;
            break;
        default:
            break;
    }
}


bool Regenerates(const FBattleUnit & Unit)
{
    return Has(Unit.GetAllEnchantments(), UE_REGENERATION) || Has(Unit.Values.Abilities, UA_REGENERATION);
}


void Refresh(FBattleState & State, size_t Index, const FBattleTables & Tables, IRandom & Random)
{
    FBattleUnit & Unit = State.Units[Index];
    BattleValues::UpdateUnit(State, Index, Tables);
    Unit.MovesLeft = BattleValues::GetMoves(State, Index, Tables);

    const EBattleSide Side = State.GetSideOf(Unit);
    if(IsUnder(State, Side, EBattleEnchantment::Terror))
    {
        // Original bug: the resistance of the side is in that of the unit already.
        const int Modifier = State.GetSide(Side).ResistanceToAll + 1;
        const int Realm = Tables.Spells[static_cast<size_t>(ToIndex(ESpell::Terror))].Realm;
        Unit.MovesLeft = (DamageRules::RollResistance(Unit, Modifier, Realm, Random) > 0) ? 0 : Unit.MovesLeft;
    }
    if(IsUnder(State, Side, EBattleEnchantment::Entangle))
    {
        Entangle(Unit);
    }
    TearWeb(Unit);
    if(Has(Unit.Effects, bue_Black_Sleep))
    {
        Unit.MovesLeft = 0;
    }
    Confuse(State, Unit, Random);
    if(Regenerates(Unit))
    {
        DamageRules::Heal(State, Index, 1, false, Tables);
    }
}

} // namespace


void RoundRules::LeakMana(FBattleState & State)
{
    for(const EBattleSide Side : {EBattleSide::Attacker, EBattleSide::Defender})
    {
        if(State.GetSide(GetOther(Side)).Get(EBattleEnchantment::ManaLeak) <= 0)
        {
            continue;
        }
        State.GetSide(Side).ManaLost += LeakedMana;
        for(FBattleUnit & Unit : State.Units)
        {
            if(IsActive(Unit) && (State.GetSideOf(Unit) == Side))
            {
                LeakManaOf(Unit);
            }
        }
    }
}


std::vector<FUnitHitBySpell> RoundRules::RollLightning(FBattleState & State, EBattleSide Caster, const FBattleTables & Tables, IRandom & Random)
{
    std::vector<FUnitHitBySpell> Hits;
    int BoltCount = Random.Roll(3) + 2;
    int AttemptCount = 0;
    // Original bug: with many dead units or friends some bolts find nobody.
    while((BoltCount > 0) && (AttemptCount < MaxLightningAttempts))
    {
        AttemptCount++;
        FBattleUnit & Unit = State.Units[static_cast<size_t>(Random.Roll(static_cast<int>(State.Units.size())) - 1)];
        if(!IsActive(Unit) || (State.GetSideOf(Unit) == Caster) || IsSparedByStorm(Unit) || (Random.Roll(2) != 1))
        {
            continue;
        }
        // Original bug: the strength is that of the spell with number 3.
        const FDamage Damage{DamageRules::RollSpell(Unit, ESpell::WallOfStone, 0, Tables, Random)};
        DamageRules::Apply(Unit, Damage);
        Hits.push_back({ESpell::CallLightning, Damage, Unit});
        BoltCount--;
        AttemptCount = 0;
    }
    return Hits;
}


std::vector<FUnitHitBySpell> RoundRules::RollWrack(FBattleState & State, EBattleSide Caster, IRandom & Random)
{
    std::vector<int> Failures(State.Units.size(), 0);
    std::vector<size_t> Figures;            // the unit of each figure that failed
    for(size_t Index = 0; Index < State.Units.size(); Index++)
    {
        const FBattleUnit & Unit = State.Units[Index];
        if(!IsActive(Unit) || (State.GetSideOf(Unit) == Caster) || IsSparedByStorm(Unit) || Has(Unit.Values.Immunities, USA_IMMUNITY_DEATH))
        {
            continue;
        }
        for(int Figure = 0; Figure < Unit.Figures; Figure++)
        {
            if(DamageRules::RollResistance(Unit, 1, sbr_Death, Random) > 0)
            {
                Failures[Index]++;
                Figures.push_back(Index);
            }
        }
    }
    Figures.resize(std::min(Figures.size(), MaxWrackedFigures));        // Original bug: the others wrote over other variables.

    // Original bug: each figure that failed gives the damage of all of them.
    std::vector<FUnitHitBySpell> Hits;
    for(const size_t Index : Figures)
    {
        FBattleUnit & Unit = State.Units[Index];
        if(IsActive(Unit))
        {
            const FDamage Damage{Failures[Index]};
            DamageRules::Apply(Unit, Damage);
            Hits.push_back({ESpell::Wrack, Damage, Unit});
        }
    }
    return Hits;
}


std::vector<FUnitHitBySpell> RoundRules::Start(FBattleState & State, const FBattleTables & Tables, IRandom & Random)
{
    State.Round++;
    State.ActiveSide = EBattleSide::Defender;

    LeakMana(State);
    std::vector<FUnitHitBySpell> Hits;
    const auto Add = [&Hits](const std::vector<FUnitHitBySpell> & More) { Hits.insert(Hits.end(), More.begin(), More.end()); };
    for(const EBattleSide Side : {EBattleSide::Attacker, EBattleSide::Defender})
    {
        if(State.GetSide(Side).Get(EBattleEnchantment::CallLightning) != 0)
        {
            Add(RollLightning(State, Side, Tables, Random));
        }
    }
    for(const EBattleSide Side : {EBattleSide::Attacker, EBattleSide::Defender})
    {
        if(State.GetSide(Side).Get(EBattleEnchantment::Wrack) != 0)
        {
            Add(RollWrack(State, Side, Random));
        }
    }

    BattleValues::UpdateSides(State);
    for(size_t Index = 0; Index < State.Units.size(); Index++)
    {
        FBattleUnit & Unit = State.Units[Index];
        Unit.AttackCount = 0;
        if(!IsActive(Unit))
        {
            continue;
        }
        const bool bIsInvader = State.Field.bIsTown && (State.GetSideOf(Unit) == EBattleSide::Attacker) && FBattleField::IsInTown(Unit.Square);
        State.TownDamage += bIsInvader ? 1 : 0;
        Refresh(State, Index, Tables, Random);
    }
    return Hits;
}


std::optional<FBattleResult> RoundRules::GetResult(const FBattleState & State)
{
    if(State.FledSide)
    {
        return FBattleResult{GetOther(*State.FledSide), EBattleEnd::Fled};
    }
    // A unit that is confused and fights for the others still counts for its own side.
    const auto HasUnits = [&State](EBattleSide Side)
    {
        return std::any_of(State.Units.begin(), State.Units.end(), [&State, Side](const FBattleUnit & Unit)
        {
            const EBattleSide Fights = State.GetSideOf(Unit);
            return IsActive(Unit) && (((Unit.Confusion == 2) ? GetOther(Fights) : Fights) == Side);
        });
    };
    if(!HasUnits(EBattleSide::Attacker))
    {
        return FBattleResult{EBattleSide::Defender, EBattleEnd::Destroyed};
    }
    if(!HasUnits(EBattleSide::Defender))
    {
        return FBattleResult{EBattleSide::Attacker, EBattleEnd::Destroyed};
    }
    return (State.Round > MaxRound) ? std::optional(FBattleResult{EBattleSide::Defender, EBattleEnd::TooManyRounds}) : std::nullopt;
}
