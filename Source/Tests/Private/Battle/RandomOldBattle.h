#ifndef TESTS_RANDOM_OLD_BATTLE_H
#define TESTS_RANDOM_OLD_BATTLE_H

#include <cstdint>
#include <memory>
#include <random>
#include <vector>

#include "Support/OldBattle.h"

namespace BattleFakes
{

// Battles of the old code with everything that can happen, and much that can not.
class FRandomOldBattle
{
public:
    explicit FRandomOldBattle(uint32_t Seed);

    int Below(int Limit);                                               // 0 to Limit - 1
    int From(int First, int Last);
    bool OneIn(int Count) { return Below(Count) == 0; }
    uint32_t PickBits(uint32_t Allowed, int MaxCount);                  // 0 to MaxCount of them
    template<typename T>
    T PickOne(const std::vector<T> & Values) { return Values[static_cast<size_t>(Below(static_cast<int>(Values.size())))]; }

    // Ends the one before. Overland enchantments, field and sides are random.
    void Start();
    void RandomizeOverlandEnchantments();
    void RandomizeSides();

    // Level, weapons, mutations, enchantments, damage, and for heroes abilities and items are random. Gives the index in battle_units.
    int Add(EUnitType Type, int Player);
    int AddAny();
    void RandomizeMapUnit(int16_t Slot, int HeroSlot);                  // index in _UNITS; -1: no hero

    // What happened to it in the battle before
    void RandomizeBattleUnit(int Index);
    // Any attack, ability and immunity
    void RandomizeSpecials(int Index);
    void RandomizeStrength(int Index);
    void RandomizeSquares(int Attacker, int Defender);

    void End() { Battle.reset(); }

    int GetAttacker() const { return Attacker; }
    int GetDefender() const { return Defender; }

private:
    void RandomizeHero(int Player, int Type, int HeroSlot);
    void RandomizeItem(int Slot);
    void RandomizeDamage(int16_t Slot);

    std::mt19937 Engine;
    std::unique_ptr<FOldBattle> Battle;
    int Attacker = 0;
    int Defender = 1;
    std::vector<int> HeroCounts;        // of each player
};

} // namespace BattleFakes

#endif // TESTS_RANDOM_OLD_BATTLE_H
