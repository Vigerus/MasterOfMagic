#ifndef BATTLE_BATTLE_DICE_H
#define BATTLE_BATTLE_DICE_H

class IRandom;

// One die for each point of strength or defense. ToHit and ToBlock: in tens of percent, on top of 30 %
int RollHits(IRandom & Random, int Strength, int ToHit);        // at least 10 % per die
int RollBlocks(IRandom & Random, int Defense, int ToBlock);

#endif // BATTLE_BATTLE_DICE_H
