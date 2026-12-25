#include "BattleValues.h"

#include <algorithm>

#include "BattleHelpers.h"
#include "ValueCalculation.h"

namespace
{

constexpr int FlightMoves = 6;
constexpr int WingMoves = 4;
constexpr int EnduranceMoves = 2;
constexpr int TownDefense = 3;

// FBattleSide::Enchantments: where light and darkness come from
constexpr int FromTown = 2;
constexpr int FromEternalNight = 3;


// Original bug: damage above 127 is a negative number on the map, and the unit gets more figures than it can have.
void SetDamage(FBattleUnit & Unit, int MaxFigures)
{
    const int Damage = Unit.Source.Damage;
    const int Hits = GetSafeHits(Unit);
    Unit.Damage.Normal = ToUnsignedByte(Damage);
    Unit.FrontDamage = ToSignedByte(Damage % Hits);
    Unit.Figures = ToSignedByte(MaxFigures - (Damage / Hits));
}


void AddLightAndDarkness(FBattleState & State)
{
    FBattleSide & Attacker = State.GetSide(EBattleSide::Attacker);
    FBattleSide & Defender = State.GetSide(EBattleSide::Defender);
    int & AttackerDarkness = Attacker.Enchantments[static_cast<size_t>(EBattleEnchantment::Darkness)];
    int & DefenderDarkness = Defender.Enchantments[static_cast<size_t>(EBattleEnchantment::Darkness)];
    int & DefenderLight = Defender.Enchantments[static_cast<size_t>(EBattleEnchantment::TrueLight)];

    if(State.Field.bHasCloudOfShadow)
    {
        DefenderDarkness = FromTown;
    }
    if(State.Field.bHasHeavenlyLight)
    {
        DefenderLight = FromTown;
    }
    if(DefenderLight == FromTown)
    {
        return;
    }
    const FOverlandEnchantmentSet & Enchantments = State.World.Enchantments;
    const bool bByAttacker = Enchantments.Has(Attacker.Wizard, EOverlandEnchantment::EternalNight);
    const bool bByDefender = Enchantments.Has(Defender.Wizard, EOverlandEnchantment::EternalNight);
    const bool bByOthers = Enchantments.Count(EOverlandEnchantment::EternalNight) > ((bByAttacker ? 1 : 0) + (bByDefender ? 1 : 0));
    if(bByAttacker || bByOthers)
    {
        AttackerDarkness = FromEternalNight;
    }
    if(bByDefender || bByOthers)
    {
        DefenderDarkness = FromEternalNight;
    }
}


int GetLeadership(const FBattleUnitSource & Source)
{
    const uint32_t Abilities = Source.Hero ? Source.Hero->Abilities : 0;
    if(Has(Abilities, HSA_LEADERSHIP2))
    {
        return (Source.Level + 1) / 2;
    }
    return Has(Abilities, HSA_LEADERSHIP) ? ((Source.Level + 1) / 3) : 0;
}


int GetPrayerMaster(const FBattleUnitSource & Source)
{
    const uint32_t Abilities = Source.Hero ? Source.Hero->Abilities : 0;
    if(Has(Abilities, HSA_PRAYERMASTER2))
    {
        return ((Source.Level + 1) * 3) / 2;
    }
    return Has(Abilities, HSA_PRAYERMASTER) ? (Source.Level + 1) : 0;
}


void AddBestOf(FBattleSide & Side, const FBattleUnit & Unit)
{
    const FBattleValues & Values = Unit.Values;
    if(Has(Values.SpellAbilities, USA_HOLYBONUS))
    {
        Side.HolyBonus = std::max(Side.HolyBonus, Values.SpecialStrength);
    }
    if(Has(Values.SpellAbilities, USA_RESISTALL))
    {
        Side.ResistanceToAll = std::max(Side.ResistanceToAll, Values.SpecialStrength);
    }
    Side.ResistanceToAll = std::max(Side.ResistanceToAll, GetPrayerMaster(Unit.Source));
    Side.Leadership = std::max(Side.Leadership, GetLeadership(Unit.Source));
}


// Own ships are faster and those of others slower. Several wizards can keep it at once.
int ApplyWindMastery(int Moves, FWizardId Controller, const FOverlandEnchantmentSet & Enchantments)
{
    const int Friends = Enchantments.Has(Controller, EOverlandEnchantment::WindMastery) ? 1 : 0;
    const int Enemies = Enchantments.Count(EOverlandEnchantment::WindMastery) - Friends;
    if(Friends > Enemies)
    {
        return (Moves * 3) / 2;
    }
    return (Friends < Enemies) ? (Moves / 2) : Moves;
}

} // namespace


FBattleUnit BattleValues::MakeUnit(const FBattleUnitSource & Source, const FBattleWorld & World, const FBattleTables & Tables)
{
    FBattleUnit Unit;
    Unit.Source = Source;
    Unit.Controller = Source.Owner;

    const FUnitTypeInfo & Info = Tables.GetInfo(Unit);
    Unit.Ammo = Info.Ammo;
    FBattleValues & Values = Unit.Values;
    Values.RangedType = Info.RangedType;
    Values.Race = Info.Race;
    Values.MoveFlags = Info.MoveFlags;
    Values.Abilities = Info.Abilities;
    Values.Immunities = Info.Immunities;
    Values.SpellAbilities = Info.SpellAbilities;
    Values.Attributes = Info.AttackAttributes;
    // The number in the table is for one of both. Only a unit with all gazes also has a poison touch.
    const bool bIsPoisonous = Has(Info.AttackAttributes, Att_Poison);
    Values.PoisonStrength = bIsPoisonous ? Info.SpecialStrength : 0;
    Values.SpecialStrength = (bIsPoisonous && (Info.RangedType != srat_MultiGaze)) ? 0 : Info.SpecialStrength;

    UValueCalculation Calculation(Unit, Info, World);
    Calculation.CalculateBase();
    Calculation.CalculateBaseHits();

    const bool bHasFlight = Has(Source.Enchantments | Values.ItemEnchantments, UE_FLIGHT);
    Unit.MovesLeft = (bHasFlight && (Source.Moves < 3)) ? FlightMoves : ToSignedByte(Source.Moves);
    Unit.Mana = Values.MaxMana;
    SetDamage(Unit, Info.Figures);
    // Original bug: only the charges of the first item can be used.
    if(Source.Hero && Source.Hero->Items[0])
    {
        Unit.ItemCharges = std::max(Source.Hero->Items[0]->SpellCharges, 0);
    }
    return Unit;
}


void BattleValues::UpdateSides(FBattleState & State)
{
    AddLightAndDarkness(State);
    for(FBattleSide & Side : State.Sides)
    {
        Side.Leadership = 0;
        Side.HolyBonus = 0;
        Side.ResistanceToAll = 0;
    }
    for(FBattleUnit & Unit : State.Units)
    {
        if(Unit.State != EBattleUnitState::Active)
        {
            continue;
        }
        const EBattleSide Side = State.GetSideOf(Unit);
        // Original bug: meant for walls. UpdateUnit() calculates the defense anew, so this is lost.
        if(State.Field.bIsTown && (Side == EBattleSide::Defender))
        {
            Unit.Values.Defense = ToSignedByte(Unit.Values.Defense + TownDefense);
        }
        AddBestOf(State.GetSide(Side), Unit);
    }
    for(FBattleSide & Side : State.Sides)
    {
        // Original bug: monsters get no resistance from Holy Bonus.
        Side.ResistanceToAll += Side.Wizard.IsValid() ? Side.HolyBonus : 0;
    }
}


void BattleValues::UpdateUnit(FBattleState & State, size_t Unit, const FBattleTables & Tables)
{
    FBattleUnit & Updated = State.Units[Unit];
    UValueCalculation Calculation(Updated, Tables.GetInfo(Updated), State.World);
    Calculation.CalculateBase();
    Calculation.AddBattle(State);
}


int BattleValues::GetMoves(const FBattleState & State, size_t Unit, const FBattleTables & Tables)
{
    const FBattleUnit & Mover = State.Units[Unit];
    if(Mover.WebHits > 0)
    {
        return 0;
    }
    const FUnitTypeInfo & Info = Tables.GetInfo(Mover);
    uint32_t Enchantments = Mover.GetAllEnchantments();
    int Moves = Info.Moves;
    if(Mover.Source.Hero)
    {
        // Original bug: the items are those of the controller's hero in this slot.
        for(const std::optional<FItem> & Item : State.GetSide(State.GetSideOf(Mover)).HeroItems[static_cast<size_t>(Mover.Source.Hero->Slot)])
        {
            Moves += Item ? Item->Moves : 0;
            Enchantments |= (Item && Has(Item->Powers, IP_ENDURANCE)) ? UE_ENDURANCE : 0;
        }
    }
    if(Info.TransportCapacity > 0)
    {
        Moves = ApplyWindMastery(Moves, Mover.Controller, State.World.Enchantments);
    }
    if(Has(Enchantments, UE_FLIGHT))
    {
        Moves = std::max(Moves, FlightMoves);
    }
    if(Has(Mover.Source.Mutations, CC_FLIGHT))
    {
        Moves = std::max(Moves, WingMoves);
    }
    Moves += Has(Enchantments, UE_ENDURANCE) ? EnduranceMoves : 0;
    return Has(Mover.Effects, bue_Haste) ? (Moves * 2) : Moves;
}
