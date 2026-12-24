#include "OldBattle.h"

#include <cassert>
#include <cstddef>
#include <cstring>

#include "MOX_DAT.h"

#include "CMBMAGIC.h"
#include "COMBINIT.h"
#include "OldGameUnits.h"
#include "UNITTYPE.h"

FOldBattle::FOldBattle(int Attacker, int Defender, int Structure)
    : Memory(std::make_unique<FMemory>())
    , UnitCount(_units)
{
    std::memset(Memory.get(), 0, sizeof(FMemory));
    battle_units = Memory->Units.data();
    battlefield = &Memory->Field;
    combat_enchantments = Memory->Enchantments.data();
    _battlefield_leadership = Memory->Leadership.data();
    _battlefield_resistall = Memory->ResistanceToAll.data();
    _battlefield_holybonus = Memory->HolyBonus.data();

    _combat_attacker_player = static_cast<int16_t>(Attacker);
    _combat_defender_player = static_cast<int16_t>(Defender);
    _combat_structure = static_cast<int16_t>(Structure);
    _combat_node_type = cnt_UNDEFINED;
    _combat_total_unit_count = 0;
}


FOldBattle::~FOldBattle()
{
    battle_units = nullptr;
    battlefield = nullptr;
    combat_enchantments = nullptr;
    _battlefield_leadership = nullptr;
    _battlefield_resistall = nullptr;
    _battlefield_holybonus = nullptr;
    _combat_total_unit_count = 0;
    while(_units > UnitCount)
    {
        OldGameBridge::DropLastUnitSlot();
    }
}


int FOldBattle::Add(EUnitType Type, int Player, FBattleSquare Square)
{
    assert((_units < NUM_UNITS) && (static_cast<size_t>(_combat_total_unit_count) < Memory->Units.size()));
    const int16_t Slot = _units;
    s_UNIT & Unit = _UNITS[Slot];
    std::memset(static_cast<void *>(&Unit), 0, sizeof(Unit));
    Unit.type = ToIndex(Type);
    Unit.owner_idx = static_cast<int8_t>(Player);
    Unit.Hero_Slot = ST_UNDEFINED;
    OldGameBridge::AddUnitSlot();

    const int Index = _combat_total_unit_count++;
    Load_Battle_Unit(Slot, &battle_units[Index]);
    battle_units[Index].cgx = Square.X;
    battle_units[Index].cgy = Square.Y;
    battle_units[Index].target_cgx = Square.X;
    battle_units[Index].target_cgy = Square.Y;
    return Index;
}


void FOldBattle::Update()
{
    Calc_Battlefield_Bonuses(_combat_structure);
    for(int16_t Index = 0; Index < _combat_total_unit_count; Index++)
    {
        Battle_Unit_Regular_Stats(&battle_units[Index]);
        Battle_Unit_Special_Stats(&battle_units[Index]);
        battle_units[Index].movement_points = static_cast<int8_t>(Battle_Unit_Moves2(Index));
    }
}
