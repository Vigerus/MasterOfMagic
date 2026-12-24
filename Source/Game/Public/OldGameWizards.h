// The module Wizards for old code that knows players by their index. New code uses IWizards.
//
// For the neutral player, who is no wizard, there is nothing to change and everything is 0.

#ifndef GAME_OLD_GAME_WIZARDS_H
#define GAME_OLD_GAME_WIZARDS_H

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

// The parts of a turn, for all wizards
void UpdateMagicPower();
void ApplyGoldIncome();
void ApplyMagicIncome();                                // with research
void PayUpkeep(int Player, int Gold, int Mana);
void LimitReserves();

} // namespace OldGameBridge

#endif // GAME_OLD_GAME_WIZARDS_H
