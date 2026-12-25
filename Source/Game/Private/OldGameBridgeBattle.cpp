// The bridge for battles

#include "OldGameBridge.h"
#include "OldGameBridgeHelpers.h"
#include "OldGameUnits.h"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <iterator>

#include "Combat.h"
#include "MOM_DAT.h"
#include "MOX_DAT.h"
#include "MOX_DEF.h"

#include "CMBMAGIC.h"
#include "CMBTDEF.h"
#include "UNITTYPE.h"

static_assert((BattleTownX == MIN_CGX_CITY) && (BattleTownX + BattleTownSize - 1 == MAX_CGX_CITY));
static_assert((BattleTownY == MIN_CGY_CITY) && (BattleTownY + BattleTownSize - 1 == MAX_CGY_CITY));
static_assert(static_cast<int>(EBattleEnchantment::Count) == NUM_COMBAT_ENCHANTMENTS);
static_assert(static_cast<int>(EBattleEnchantment::Blur) * 2 == BLUR_ATTKR);
static_assert(static_cast<int>(EBattleEnchantment::CounterMagic) * 2 == COUNTER_MAGIC_ATTKR);

namespace
{

using namespace OldGameBridge;

constexpr int WeaponMask = 0x03;
constexpr int InBattleOnly = 9;         // s_UNIT.wp

int8_t ToByte(int Value)
{
    return static_cast<int8_t>(Value);
}

FHeroItems ReadHeroItems(int Player, int HeroSlot)
{
    FHeroItems Items;
    for(size_t Index = 0; Index < Items.size(); Index++)
    {
        const int Item = _players[Player].Heroes[HeroSlot].Items[Index];
        if(Item > ST_UNDEFINED)
        {
            Items[Index] = ReadItemAt(Item);
        }
    }
    return Items;
}

// As Battle_Unit_Is_Summoned_Creature() does, but for a unit of the map
bool IsSummoned(const s_UNIT & Unit)
{
    constexpr ESpell Spells[] = {ESpell::FireElemental, ESpell::EarthElemental, ESpell::PhantomBeast, ESpell::PhantomWarriors, ESpell::AirElemental};
    return (Unit.wp == InBattleOnly) || (Unit.type == ToIndex(EUnitType::Demon))
        || std::any_of(std::begin(Spells), std::end(Spells), [&Unit](ESpell Spell) { return spell_data_table[ToIndex(Spell)].unit_type == Unit.type; });
}

EWallState ToWallState(int Old)
{
    switch(Old)
    {
        case 0: return EWallState::None;
        case 1: return EWallState::Intact;
        default: return EWallState::Broken;
    }
}

} // namespace


FBattleUnitSource OldGameBridge::ReadBattleUnitSource(int UnitSlot)
{
    const s_UNIT & Old = _UNITS[UnitSlot];
    FBattleUnitSource Source;
    Source.Id = ToUnitId(UnitSlot);
    Source.Owner = ToWizardId(Old.owner_idx);
    Source.Type = static_cast<EUnitType>(static_cast<uint8_t>(Old.type));
    Source.Level = Old.Level;
    Source.Damage = Old.Damage;
    Source.Moves = GetUnitMoves(UnitSlot);
    Source.Weapons = Old.mutations & WeaponMask;
    Source.Mutations = static_cast<uint8_t>(Old.mutations & ~WeaponMask);
    Source.Enchantments = Old.enchantments;
    if(Old.Hero_Slot > ST_UNDEFINED)
    {
        assert((Old.owner_idx >= 0) && "the hero is dead");
        const s_HERO & OldHero = _HEROES2[Old.owner_idx]->heroes[Old.type];
        Source.Hero = FBattleHero{Old.Hero_Slot, OldHero.abilities, OldHero.Casting_Skill, ReadHeroItems(Old.owner_idx, Old.Hero_Slot)};
    }
    Source.bIsSummoned = IsSummoned(Old);
    return Source;
}


FBattleUnit OldGameBridge::ReadBattleUnit(const s_BATTLE_UNIT & Old)
{
    FBattleUnit Unit;
    Unit.Source = ReadBattleUnitSource(Old.unit_idx);
    Unit.Controller = ToWizardId(Old.controller_idx);
    Unit.State = static_cast<EBattleUnitState>(Old.status);
    Unit.Square = FBattleSquare{Old.cgx, Old.cgy};
    Unit.Target = FBattleSquare{Old.target_cgx, Old.target_cgy};
    Unit.Figures = Old.figure_cnt;
    Unit.FrontDamage = Old.front_figure_damage;
    Unit.Damage = FDamage{Old.damage[dt_Normal], Old.damage[dt_Drain], Old.damage[dt_Doom]};
    Unit.ExtraHits = Old.Extra_Hits;
    Unit.MovesLeft = Old.movement_points;
    Unit.Ammo = Old.ammo;
    Unit.Mana = Old.mana;
    Unit.ItemCharges = Old.item_charges;
    Unit.WebHits = Old.Web_HP;
    Unit.AttackCount = Old.Suppression;
    Unit.Confusion = Old.confusion_state;
    Unit.Enchantments = Old.enchantments;
    Unit.Effects = static_cast<uint16_t>(Old.combat_effects);

    FBattleValues & Values = Unit.Values;
    Values.Melee = Old.melee;
    Values.Ranged = Old.ranged;
    Values.RangedType = Old.ranged_type;
    Values.Defense = Old.defense;
    Values.Resistance = Old.resist;
    Values.Hits = Old.hits;
    Values.ToHit = Old.tohit;
    Values.MeleeToHit = Old.melee_tohit;
    Values.RangedToHit = Old.ranged_tohit;
    Values.ToBlock = Old.toblock;
    Values.Race = static_cast<ERace>(Old.race);
    Values.WeaponBonus = Old.Weapon_Plus1;
    Values.SpecialStrength = Old.Spec_Att_Attrib;
    Values.PoisonStrength = Old.Poison_Strength;
    Values.MaxMana = Old.mana_max;
    Values.MoveFlags = Old.Move_Flags;
    Values.Abilities = Old.Abilities;
    Values.Immunities = static_cast<uint16_t>(Old.Attribs_1);
    Values.SpellAbilities = static_cast<uint8_t>(Old.Attribs_2);
    Values.Attributes = Old.attack_attributes;
    Values.MeleeAttributes = Old.melee_attack_attributes;
    Values.RangedAttributes = Old.ranged_attack_attributes;
    Values.ItemEnchantments = Old.item_enchantments;
    Values.Bonus = FValueChange{Old.Gold_Melee, Old.Gold_Ranged, Old.Gold_Defense, Old.Gold_Resist, Old.Gold_Hits};
    Values.Penalty = FValueChange{Old.Grey_Melee, Old.Grey_Ranged, Old.Grey_Defense, Old.Grey_Resist, 0};
    return Unit;
}


void OldGameBridge::WriteBattleUnit(const FBattleUnit & Unit, s_BATTLE_UNIT & Old)
{
    s_UNIT & OldUnit = _UNITS[Old.unit_idx];
    assert(Unit.Source.Id == ToUnitId(Old.unit_idx));
    OldUnit.enchantments = Unit.Source.Enchantments;
    OldUnit.mutations = static_cast<uint8_t>(Unit.Source.Mutations | Unit.Source.Weapons);
    if(Unit.Source.bIsSummoned && (Unit.Figures == 0))
    {
        OldUnit.wp = InBattleOnly;
    }

    Old.controller_idx = ToByte(ToPlayerIndex(Unit.Controller));
    Old.status = ToByte(static_cast<int>(Unit.State));
    Old.cgx = Unit.Square.X;
    Old.cgy = Unit.Square.Y;
    Old.target_cgx = Unit.Target.X;
    Old.target_cgy = Unit.Target.Y;
    Old.figure_cnt = ToByte(Unit.Figures);
    Old.front_figure_damage = ToByte(Unit.FrontDamage);
    Old.damage[dt_Normal] = static_cast<uint8_t>(Unit.Damage.Normal);
    Old.damage[dt_Drain] = static_cast<uint8_t>(Unit.Damage.Drained);
    Old.damage[dt_Doom] = static_cast<uint8_t>(Unit.Damage.Irreversible);
    Old.Extra_Hits = ToByte(Unit.ExtraHits);
    Old.movement_points = ToByte(Unit.MovesLeft);
    Old.ammo = ToByte(Unit.Ammo);
    Old.mana = static_cast<uint8_t>(Unit.Mana);
    Old.item_charges = ToByte(Unit.ItemCharges);
    Old.Web_HP = ToByte(Unit.WebHits);
    Old.Suppression = ToByte(Unit.AttackCount);
    Old.confusion_state = ToByte(Unit.Confusion);
    Old.enchantments = Unit.Enchantments;
    Old.combat_effects = static_cast<int16_t>(Unit.Effects);

    const FBattleValues & Values = Unit.Values;
    Old.melee = ToByte(Values.Melee);
    Old.ranged = ToByte(Values.Ranged);
    Old.ranged_type = ToByte(Values.RangedType);
    Old.defense = ToByte(Values.Defense);
    Old.resist = ToByte(Values.Resistance);
    Old.hits = ToByte(Values.Hits);
    Old.tohit = ToByte(Values.ToHit);
    Old.melee_tohit = ToByte(Values.MeleeToHit);
    Old.ranged_tohit = ToByte(Values.RangedToHit);
    Old.toblock = ToByte(Values.ToBlock);
    Old.race = ToByte(ToIndex(Values.Race));
    Old.Weapon_Plus1 = ToByte(Values.WeaponBonus);
    Old.Spec_Att_Attrib = ToByte(Values.SpecialStrength);
    Old.Poison_Strength = ToByte(Values.PoisonStrength);
    Old.mana_max = static_cast<uint8_t>(Values.MaxMana);
    Old.Move_Flags = static_cast<uint16_t>(Values.MoveFlags);
    Old.Abilities = static_cast<uint16_t>(Values.Abilities);
    Old.Attribs_1 = static_cast<int16_t>(Values.Immunities);
    Old.Attribs_2 = ToByte(static_cast<int>(Values.SpellAbilities));
    Old.attack_attributes = static_cast<uint16_t>(Values.Attributes);
    Old.melee_attack_attributes = static_cast<uint16_t>(Values.MeleeAttributes);
    Old.ranged_attack_attributes = static_cast<uint16_t>(Values.RangedAttributes);
    Old.item_enchantments = Values.ItemEnchantments;
    Old.Gold_Melee = ToByte(Values.Bonus.Melee);
    Old.Gold_Ranged = ToByte(Values.Bonus.Ranged);
    Old.Gold_Defense = ToByte(Values.Bonus.Defense);
    Old.Gold_Resist = ToByte(Values.Bonus.Resistance);
    Old.Gold_Hits = ToByte(Values.Bonus.Hits);
    Old.Grey_Melee = ToByte(Values.Penalty.Melee);
    Old.Grey_Ranged = ToByte(Values.Penalty.Ranged);
    Old.Grey_Defense = ToByte(Values.Penalty.Defense);
    Old.Grey_Resist = ToByte(Values.Penalty.Resistance);
}


FBattleWorld OldGameBridge::ReadBattleWorld()
{
    return FBattleWorld{ReadOverlandEnchantments(), _players[HUMAN_PLAYER_IDX].Globals[ToIndex(EOverlandEnchantment::ChaosSurge)] > 0};
}


FBattleState OldGameBridge::ReadBattle()
{
    FBattleState State;
    State.World = ReadBattleWorld();

    FBattleField & Field = State.Field;
    std::copy(std::begin(battlefield->MoveCost_Ground), std::end(battlefield->MoveCost_Ground), Field.Terrain.Ground.begin());
    std::copy(std::begin(battlefield->MoveCost_Teleport), std::end(battlefield->MoveCost_Teleport), Field.Terrain.Air.begin());
    std::copy(std::begin(battlefield->MoveCost_Sailing), std::end(battlefield->MoveCost_Sailing), Field.Terrain.Water.begin());
    Field.bHasBuildingInMiddle = (battlefield->center_square_structure != CS_None);
    Field.bHasFlyingFortress = (battlefield->city_enchantments[ToIndex(ECityEnchantment::FlyingFortress)] > 0);
    Field.bIsTown = (_combat_structure == cs_City);
    Field.Node = _combat_node_type;
    Field.bHasWalls = (battlefield->walled != ST_FALSE);
    for(size_t Y = 0; Y < Field.Walls.size(); Y++)
    {
        std::transform(std::begin(battlefield->walls[Y]), std::end(battlefield->walls[Y]), Field.Walls[Y].begin(), ToWallState);
    }
    Field.bHasWallOfFire = (battlefield->wall_of_fire > ST_FALSE);
    Field.bHasWallOfDarkness = (battlefield->wall_of_darkness == ST_TRUE);
    Field.bHasCloudOfShadow = (battlefield->city_enchantments[ToIndex(ECityEnchantment::CloudOfShadow)] > 0);
    Field.bHasHeavenlyLight = (battlefield->city_enchantments[ToIndex(ECityEnchantment::HeavenlyLight)] > 0);

    for(size_t Side = 0; Side < State.Sides.size(); Side++)
    {
        const int Player = (Side == 0) ? _combat_attacker_player : _combat_defender_player;
        FBattleSide & New = State.Sides[Side];
        New.Wizard = ToWizardId(Player);
        for(size_t Index = 0; Index < New.Enchantments.size(); Index++)
        {
            New.Enchantments[Index] = combat_enchantments[(Index * 2) + Side];
        }
        New.Leadership = _battlefield_leadership[Player];
        New.HolyBonus = _battlefield_holybonus[Player];
        New.ResistanceToAll = _battlefield_resistall[Player];
        if(New.Wizard.IsValid())
        {
            for(size_t Slot = 0; Slot < New.HeroItems.size(); Slot++)
            {
                New.HeroItems[Slot] = ReadHeroItems(Player, static_cast<int>(Slot));
            }
        }
    }
    std::transform(battle_units, battle_units + _combat_total_unit_count, std::back_inserter(State.Units), ReadBattleUnit);
    for(size_t Index = 0; Index < State.Units.size(); Index++)
    {
        State.Units[Index].Id = FBattleUnitId(static_cast<uint32_t>(Index + 1));
    }
    return State;
}


void OldGameBridge::WriteBattle(const FBattleState & State)
{
    for(size_t Y = 0; Y < State.Field.Walls.size(); Y++)
    {
        std::transform(State.Field.Walls[Y].begin(), State.Field.Walls[Y].end(), std::begin(battlefield->walls[Y]),
            [](EWallState Wall) { return static_cast<int16_t>(Wall); });
    }
    for(size_t Side = 0; Side < State.Sides.size(); Side++)
    {
        const int Player = (Side == 0) ? _combat_attacker_player : _combat_defender_player;
        const FBattleSide & New = State.Sides[Side];
        for(size_t Index = 0; Index < New.Enchantments.size(); Index++)
        {
            combat_enchantments[(Index * 2) + Side] = ToByte(New.Enchantments[Index]);
        }
        _battlefield_leadership[Player] = static_cast<int16_t>(New.Leadership);
        _battlefield_holybonus[Player] = static_cast<int16_t>(New.HolyBonus);
        _battlefield_resistall[Player] = static_cast<int16_t>(New.ResistanceToAll);
    }
    assert(State.Units.size() == static_cast<size_t>(_combat_total_unit_count));
    for(size_t Index = 0; Index < State.Units.size(); Index++)
    {
        WriteBattleUnit(State.Units[Index], battle_units[Index]);
    }
}
