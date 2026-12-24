#ifndef TESTS_OLD_BATTLE_H
#define TESTS_OLD_BATTLE_H

#include <array>
#include <cstdint>
#include <memory>

#include "MOM_DAT.h"

#include "Combat.h"

#include "BattleDefs.h"
#include "BattleSquare.h"
#include "GameDefs.h"
#include "UnitTypes.h"

// A battle of the old code without its screen: the arrays and globals that the rules use, for as long as this lives.
// Needs a world, so FOldGame::StartNewWorld() comes first. Tests change battle_units[], _UNITS[], *battlefield and combat_enchantments as they like.
class FOldBattle
{
public:
    FOldBattle(int Attacker, int Defender, int Structure = 0);     // players; cs_
    ~FOldBattle();
    FOldBattle(const FOldBattle &) = delete;
    FOldBattle & operator=(const FOldBattle &) = delete;

    // Creates a new unit of the map and brings it into the battle, without the effects of the battlefield. Gives its index in battle_units.
    int Add(EUnitType Type, int Player, FBattleSquare Square);

    // Both sides and all units, as at the start of a turn
    static void Update();

private:
    struct FMemory
    {
        std::array<s_BATTLE_UNIT, MAX_BATTLE_UNIT_SLOT_COUNT> Units;
        s_BATTLEFIELD Field;
        std::array<int8_t, NUM_COMBAT_ENCHANTMENTS * 2> Enchantments;
        std::array<int16_t, NUM_PLAYERS + 1> Leadership;
        std::array<int16_t, NUM_PLAYERS + 1> ResistanceToAll;
        std::array<int16_t, NUM_PLAYERS + 1> HolyBonus;
    };

    std::unique_ptr<FMemory> Memory;
    int16_t UnitCount;                  // of the map, before
};

#endif // TESTS_OLD_BATTLE_H
