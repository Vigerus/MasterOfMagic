// The module Wizards for old code that knows players by their index. New code uses IWizards.
//
// For the neutral player, who is no wizard, there is nothing to change and everything is 0.

#ifndef GAME_OLD_GAME_WIZARDS_H
#define GAME_OLD_GAME_WIZARDS_H

#include <cstdint>

namespace OldGameBridge
{

void AddGold(int Player, int Amount);
void AddMana(int Player, int Amount);
void ExchangeGoldForMana(int Player, int Gold);
void ExchangeManaForGold(int Player, int Mana);

int GetCastingSkill(int Player);                        // without heroes
int GetCastingCostReduction(int Player, int Spell);     // percent
int GetResearchBonus(int Player, int Spell);            // percent

// What the magic power gives per turn
struct FOldMagicIncome
{
    int Mana = 0;
    int Research = 0;
    int Skill = 0;
};
FOldMagicIncome GetMagicIncome(int Player);
int GetResearchPoints(int Player);                      // before the bonus for the spell

// What a wizard has more or less after a turn, as the main screen shows it. Not what the turn really brings: that is ApplyGoldIncome(),
// which sells the spare food of each town alone.
struct FOldIncome
{
    int16_t Gold = 0;
    int16_t Food = 0;
    int16_t Mana = 0;
};
FOldIncome GetIncome(int Player);
int16_t GetManaUpkeep(int Player);                      // units, towns and overland enchantments
int16_t GetTownEnchantmentUpkeep(int Slot, int Player); // the enchantments of this player in the town

// The parts of a turn, for all wizards
void UpdateMagicPower();
void ApplyGoldIncome();
void ApplyMagicIncome();                                // with research
void PayUpkeep(int Player, int Gold, int Mana);
void LimitReserves();

} // namespace OldGameBridge

#endif // GAME_OLD_GAME_WIZARDS_H
