#include "RandomOldBattle.h"

#include <algorithm>
#include <array>
#include <cstddef>

#include "MOM_DAT.h"
#include "MOX_DAT.h"

#include "Combat.h"
#include "COMBINIT.h"
#include "UNITTYPE.h"

#include "CityEnchantments.h"
#include "HeroDefs.h"
#include "OldGameBridge.h"
#include "OldGameBridgeHelpers.h"
#include "OldGameUnits.h"
#include "OverlandEnchantments.h"
#include "Races.h"
#include "UnitDefs.h"

namespace
{

constexpr int WizardCount = 5;
constexpr uint32_t AllBits = 0xFFFFFFFF;
constexpr uint32_t AllAttributes = Att_ArmorPrc | Att_1stStrike | Att_Poison | Att_LifeSteal | Att_DoomDmg | Att_Destruct | Att_Illusion | Att_StnTouch
    | Att_DthTouch | Att_PwrDrain | Att_DsplEvil | Att_EldrWeap;

} // namespace


BattleFakes::FRandomOldBattle::FRandomOldBattle(uint32_t Seed)
    : Engine(Seed)
{
}


int BattleFakes::FRandomOldBattle::Below(int Limit)
{
    return static_cast<int>(Engine() % static_cast<uint32_t>(Limit));
}


int BattleFakes::FRandomOldBattle::From(int First, int Last)
{
    return First + Below(Last - First + 1);
}


uint32_t BattleFakes::FRandomOldBattle::PickBits(uint32_t Allowed, int MaxCount)
{
    uint32_t Bits = 0;
    for(int Count = Below(MaxCount + 1); Count > 0; Count--)
    {
        Bits |= 1u << Below(32);
    }
    return Bits & Allowed;
}


void BattleFakes::FRandomOldBattle::Start()
{
    Battle.reset();
    HeroCounts.assign(NUM_PLAYERS, 0);
    Attacker = Below(NUM_PLAYERS);
    Defender = (Attacker + 1 + Below(NUM_PLAYERS - 1)) % NUM_PLAYERS;
    const bool bIsTown = OneIn(2);
    Battle = std::make_unique<FOldBattle>(Attacker, Defender, bIsTown ? cs_City : 0);
    _combat_node_type = static_cast<int16_t>(OneIn(3) ? From(cnt_Sorcery, cnt_Chaos) : cnt_UNDEFINED);
    battlefield->walled = OneIn(2) ? ST_TRUE : ST_FALSE;
    for(auto & Row : battlefield->walls)
    {
        for(auto & Wall : Row)
        {
            Wall = static_cast<int16_t>(Below(3));
        }
    }
    battlefield->wall_of_fire = OneIn(3) ? ST_TRUE : ST_FALSE;
    battlefield->wall_of_darkness = OneIn(4) ? ST_TRUE : ST_FALSE;
    battlefield->city_enchantments[ToIndex(ECityEnchantment::CloudOfShadow)] = OneIn(5) ? 1 : 0;
    battlefield->city_enchantments[ToIndex(ECityEnchantment::HeavenlyLight)] = OneIn(5) ? 1 : 0;
    RandomizeOverlandEnchantments();
    RandomizeSides();
}


void BattleFakes::FRandomOldBattle::RandomizeOverlandEnchantments()
{
    for(int Player = 0; Player < WizardCount; Player++)
    {
        for(const EOverlandEnchantment Enchantment : {EOverlandEnchantment::EternalNight, EOverlandEnchantment::WindMastery, EOverlandEnchantment::HolyArms,
            EOverlandEnchantment::CharmOfLife, EOverlandEnchantment::Crusade, EOverlandEnchantment::ChaosSurge})
        {
            _players[Player].Globals[ToIndex(Enchantment)] = static_cast<uint8_t>(OneIn(5) ? (Player + 1) : 0);
        }
    }
}


void BattleFakes::FRandomOldBattle::RandomizeSides()
{
    for(int Index = 0; Index < NUM_COMBAT_ENCHANTMENTS * 2; Index++)
    {
        combat_enchantments[Index] = static_cast<int8_t>(OneIn(6) ? (OneIn(2) ? 1 : From(2, 3)) : 0);
    }
}


int BattleFakes::FRandomOldBattle::AddAny()
{
    const int Player = OneIn(2) ? Attacker : Defender;
    const bool bIsHero = OneIn(4) && (Player < WizardCount) && (HeroCounts[static_cast<size_t>(Player)] < NUM_HERO_SLOTS);
    return Add(static_cast<EUnitType>(bIsHero ? Below(NUM_HERO_TYPES) : From(FST_NORM, NUM_UNIT_TYPES - 1)), Player);
}


int BattleFakes::FRandomOldBattle::Add(EUnitType Type, int Player)
{
    const int Index = Battle->Add(Type, Player, {static_cast<int16_t>(Below(BattleWidth)), static_cast<int16_t>(Below(BattleHeight))});
    const int16_t Slot = battle_units[Index].unit_idx;
    const s_BATTLE_UNIT Before = battle_units[Index];
    RandomizeMapUnit(Slot, (ToIndex(Type) < NUM_HERO_TYPES) ? HeroCounts[static_cast<size_t>(Player)]++ : -1);
    Load_Battle_Unit(Slot, &battle_units[Index]);
    battle_units[Index].cgx = Before.cgx;
    battle_units[Index].cgy = Before.cgy;
    return Index;
}


void BattleFakes::FRandomOldBattle::RandomizeMapUnit(int16_t Slot, int HeroSlot)
{
    s_UNIT & Unit = _UNITS[Slot];
    const bool bIsHero = (HeroSlot >= 0);
    Unit.Hero_Slot = static_cast<int8_t>(HeroSlot);
    Unit.Level = static_cast<int8_t>(Below(bIsHero ? (UNIT_LEVEL_MAX + 1) : (UL_CHAMPION + 1)));
    Unit.mutations = static_cast<int8_t>(Below(4) | (OneIn(3) ? PickBits(CC_ARMOR | CC_FLIGHT | CC_BREATH | UM_UNDEAD, 8) : 0));
    Unit.enchantments = OneIn(3) ? 0 : PickBits(AllBits, 5);
    if(bIsHero)
    {
        RandomizeHero(Unit.owner_idx, Unit.type, HeroSlot);
    }
    RandomizeDamage(Slot);
}


void BattleFakes::FRandomOldBattle::RandomizeHero(int Player, int Type, int HeroSlot)
{
    // The same for all, because Calc_Battlefield_Bonuses() reads the abilities of the controller's hero of this type, not of this hero.
    const uint32_t Abilities = PickBits(AllBits, 10);
    const int CastingSkill = OneIn(3) ? 0 : From(1, 15);
    for(int Other = 0; Other < NUM_PLAYERS; Other++)
    {
        _HEROES2_writable[Other]->heroes[Type].abilities = Abilities;
        _HEROES2_writable[Other]->heroes[Type].Casting_Skill = static_cast<int8_t>(CastingSkill);
        if(Other < _num_players)
        {
            OldGameBridge::TakeOverHeroes(OldGameBridge::ToWizardId(Other));
        }
    }
    for(int Index = 0; Index < NUM_HERO_ITEMS; Index++)
    {
        const int Item = (((Player * NUM_HERO_SLOTS) + HeroSlot) * NUM_HERO_ITEMS) + Index;
        const bool bHasItem = !OneIn(3);
        _players[Player].Heroes[HeroSlot].Items[Index] = static_cast<int16_t>(bHasItem ? Item : ST_UNDEFINED);
        if(bHasItem)
        {
            RandomizeItem(Item);
        }
    }
}


void BattleFakes::FRandomOldBattle::RandomizeItem(int Slot)
{
    s_ITEM & Item = _ITEMS_writable[Slot];
    Item.name[0] = '\0';
    Item.type = static_cast<int8_t>(From(it_Sword, it_Platemail));
    Item.cost = 100;
    Item.attack = static_cast<int8_t>(Below(7));
    Item.tohit = static_cast<int8_t>(Below(4));
    Item.defense = static_cast<int8_t>(Below(7));
    Item.moves2 = static_cast<int8_t>(Below(9));
    Item.resistance = static_cast<int8_t>(Below(7));
    Item.spell_skill = static_cast<int8_t>(OneIn(2) ? 0 : (5 * From(1, 4)));
    Item.spell_save = 0;
    Item.embed_spell_idx = 0;
    Item.embed_spell_cnt = static_cast<int16_t>(OneIn(3) ? From(1, 4) : 0);
    Item.powers = PickBits(AllBits, 4);
}


// Mostly less than the unit can take. Also none left, and what gets negative above 127.
void BattleFakes::FRandomOldBattle::RandomizeDamage(int16_t Slot)
{
    _UNITS[Slot].Damage = 0;
    if(OneIn(2))
    {
        const int Total = OldGameBridge::GetUnitMaxHits(Slot) * _unit_type_table[_UNITS[Slot].type].Figures;
        const int Damage = OneIn(20) ? From(Total, Total + 20) : Below(Total);
        _UNITS[Slot].Damage = static_cast<int8_t>(OneIn(50) ? From(-100, -1) : Damage);
    }
}


void BattleFakes::FRandomOldBattle::RandomizeBattleUnit(int Index)
{
    s_BATTLE_UNIT & Unit = battle_units[Index];
    Unit.enchantments |= OneIn(2) ? PickBits(AllBits, 5) : 0;
    Unit.combat_effects = static_cast<int16_t>(OneIn(2) ? PickBits(0xFFFF, 6) : 0);
    Unit.Extra_Hits = static_cast<int8_t>(OneIn(6) ? Below(10) : 0);
    Unit.Web_HP = static_cast<int8_t>(OneIn(10) ? Below(12) : 0);
    Unit.Suppression = static_cast<int8_t>(OneIn(2) ? Below(8) : 0);
    Unit.ammo = static_cast<int8_t>(Below(9));
    Unit.mana = static_cast<uint8_t>(OneIn(2) ? Below(12) : Unit.mana_max);
    Unit.movement_points = static_cast<int8_t>(Below(16));
    if(OneIn(3))
    {
        for(uint8_t & Kind : Unit.damage)
        {
            Kind = static_cast<uint8_t>(OneIn(8) ? Below(201) : Below(12));
        }
    }
    if(OneIn(10))
    {
        Unit.controller_idx = static_cast<int8_t>((Unit.controller_idx == Attacker) ? Defender : Attacker);
    }
}


void BattleFakes::FRandomOldBattle::RandomizeSpecials(int Index)
{
    constexpr std::array Rangeds = {rat_UNDEF, rat_NONE, rat_Rock, rat_Cannon, rat_Bow, rat_Sling, rat_Unknown, rat_Lightning, rat_Fireball, rat_Sorcery,
        rat_Deathbolt, rat_Icebolt, rat_Pr_Shaman, rat_Drow, rat_Sprite, rat_Nat_Bolt, srat_Thrown, srat_FireBreath, srat_Lightning, srat_StoneGaze,
        srat_MultiGaze, srat_DeathGaze};
    s_BATTLE_UNIT & Unit = battle_units[Index];
    if(OneIn(2))
    {
        Unit.ranged_type = static_cast<int8_t>(Rangeds[static_cast<size_t>(Below(static_cast<int>(Rangeds.size())))]);
    }
    Unit.attack_attributes |= static_cast<uint16_t>(PickBits(AllAttributes, 5));
    Unit.melee_attack_attributes |= static_cast<uint16_t>(OneIn(2) ? PickBits(AllAttributes, 5) : 0);
    Unit.ranged_attack_attributes |= static_cast<uint16_t>(OneIn(2) ? PickBits(AllAttributes, 5) : 0);
    Unit.Abilities |= static_cast<uint16_t>(PickBits(0xFFFF, 4));
    Unit.Attribs_1 |= static_cast<int16_t>(OneIn(2) ? PickBits(0xFFFF, 4) : 0);
    Unit.Attribs_2 |= static_cast<int8_t>(PickBits(0xFF, 4));
    Unit.Move_Flags |= static_cast<uint16_t>(OneIn(4) ? PickBits(0xFF, 4) : 0);
    Unit.Spec_Att_Attrib = static_cast<int8_t>(From(-3, 5));
    Unit.Poison_Strength = static_cast<int8_t>(Below(6));
    Unit.race = static_cast<int8_t>(OneIn(4) ? From(ToIndex(ERace::Arcane), ToIndex(ERace::Death)) : Unit.race);
    Unit.Weapon_Plus1 = static_cast<int8_t>(OneIn(2) ? 0 : Unit.Weapon_Plus1);
}


void BattleFakes::FRandomOldBattle::RandomizeStrength(int Index)
{
    s_BATTLE_UNIT & Unit = battle_units[Index];
    if(OneIn(2))
    {
        Unit.ranged = static_cast<int8_t>(Below(15));
    }
    if(OneIn(4))
    {
        Unit.melee = static_cast<int8_t>(Below(20));
    }
}


void BattleFakes::FRandomOldBattle::RandomizeSquares(int AttackerIndex, int DefenderIndex)
{
    s_BATTLE_UNIT & First = battle_units[AttackerIndex];
    s_BATTLE_UNIT & Second = battle_units[DefenderIndex];
    const bool bIsAtTown = !OneIn(4);
    Second.cgx = static_cast<int16_t>(bIsAtTown ? From(4, 9) : From(1, BattleWidth - 2));
    Second.cgy = static_cast<int16_t>(bIsAtTown ? From(9, 14) : From(1, BattleHeight - 2));
    do
    {
        const bool bIsNear = OneIn(2);
        First.cgx = static_cast<int16_t>(bIsNear ? (Second.cgx + From(-1, 1)) : Below(BattleWidth));
        First.cgy = static_cast<int16_t>(bIsNear ? (Second.cgy + From(-1, 1)) : Below(BattleHeight));
    }
    while((First.cgx == Second.cgx) && (First.cgy == Second.cgy));
    First.target_cgx = Second.cgx;
    First.target_cgy = Second.cgy;
}
