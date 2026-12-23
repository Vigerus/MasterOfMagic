// Tactical combat

#ifndef DEFS_BATTLE_DEFS_H
#define DEFS_BATTLE_DEFS_H

// Limits
#define MAX_BATTLE_UNIT_COUNT       18
#define MAX_BATTLE_UNIT_SLOT_COUNT  36
#define CASTER_IDX_BASE             20
#define CASTER_IDX_MAX              25
#define NUM_COMBAT_ENCHANTMENTS     15

enum e_COMBAT_NODE_TYPE
{
    cnt_UNDEFINED = -1,
    cnt_Sorcery   =  0,  /* <-> ERace::Sorcery */
    cnt_Nature    =  1,  /* <-> ERace::Nature */
    cnt_Chaos     =  2   /* <-> ERace::Chaos */
};

// Attack attributes
#define Att_ArmorPrc   0x0001
#define Att_1stStrike  0x0002
#define Att_Poison     0x0004
#define Att_LifeSteal  0x0008
#define Att_DoomDmg    0x0010  // ~ do damage type 2 ...a defenseless target for enemies...unit takes the full force of the attack in damage
#define Att_Destruct   0x0020
#define Att_Illusion   0x0040
#define Att_StnTouch   0x0080
#define _noeffect100   0x0100
#define Att_DthTouch   0x0200
#define Att_PwrDrain   0x0400
#define Att_DsplEvil   0x0800
#define Att_AREAFLAG   0x1000  // sets attack count to figure count
#define Att_DMGLIMIT   0x2000  // ¿ per attack damage is set to figure hits ?
#define Att_EldrWeap   0x4000  // reduces defender's to-block by one;  ¿ OON 'Eldritch Weapon' ?
#define Att_WarpLghtn  0x8000  // sets attack count to attack strength;  ¿ OON 'Warp Lightning' ?

// Casting skill a wizard gains for each point of Life Drain damage
#define LIFE_DRAIN_MANA_PER_HIT_POINT  3

// More than figures * hits can ever be
#define NATURAL_HEALER_ALREADY_APPLIED  66

#endif // DEFS_BATTLE_DEFS_H
