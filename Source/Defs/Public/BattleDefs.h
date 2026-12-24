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

// What a unit shoots, throws or breathes. Divided by 10 it is a group
enum e_RANGED_ATTACK_TYPE
{
    rat_UNDEF        =  -1,     /* ¿ out of ammo / not enough mana ? Battle_Unit_Attack() */
    rat_NONE         =   0,     /* sbr_ NONE  AKA rat_MELEE? */
        /* BU_IsRangedUnit() checks ranged_type > 0 */
        /* Check_Attack_Melee() checks ranged_type > 0 */

    rat_Rock         =  10,     /* sbr_ NONE   */
    rat_Cannon       =  11,     /* sbr_ NONE   */

    rat_Bow          =  20,     /* sbr_ NONE   */
    rat_Sling        =  21,     /* sbr_ NONE   */
    rat_Unknown      =  22,     /* sbr_ NONE   */

    /* this group is used for assigning 'Arcane Power' - "magic ranged attack" */
    /* the OSG lists these by magic realm color */
    /* there is no Life / "White Magic" 'magic ranged attack' */
    rat_Lightning    =  30,     /* sbr_Chaos   */
    rat_Fireball     =  31,     /* sbr_Chaos   */  /* "Red Magic"   */
    rat_Sorcery      =  32,     /* sbr_Sorcery */  /* "Blue Magic"  */
    rat_Deathbolt    =  33,     /* sbr_Chaos   */  /* "Black Magic" */
    rat_Icebolt      =  34,     /* sbr_Nature  */  /* "Green Magic" */
    rat_Pr_Shaman    =  35,     /* sbr_Nature  */
    rat_Drow         =  36,     /* sbr_Chaos   */
    rat_Sprite       =  37,     /* sbr_Nature  */
    rat_Nat_Bolt     =  38,     /* sbr_Nature  */ /* hard-coded in conventional spell damage call to Battle_Unit_Defense_Special() */

    srat_Thrown      = 100,     /* Thrown Attack    sbr_NONE   */
    srat_FireBreath  = 101,     /* Breath Attack    sbr_Chaos  */  /* "Fiery Breath"     */
    srat_Lightning   = 102,     /* Breath Attack    sbr_Chaos  */  /* "Lightning Breath" */
    srat_StoneGaze   = 103,     /* Gaze Attack      sbr_Nature */
    srat_MultiGaze   = 104,     /* Gaze Attack      sbr_Chaos  */
    srat_DeathGaze   = 105      /* Gaze Attack      sbr_Death  */
};

enum e_RANGED_ATTACK_GROUP
{
    rag_Boulder =  1,   /* { 10, ...,  19} / 10 */
    rag_Missile =  2,   /* { 20, ...,  29} / 10 */
    rag_Magic   =  3,   /* { 30, ...,  39} / 10 */
    rag_Short   = 10    /* {100, ..., 109} / 10 */
};

// s_BATTLE_UNIT.status
enum e_BATTLE_UNIT_STATUS
{
    bus_Active      = 0,  /* ~== Alive; checked for 'attackable' target */
    bus_Recalled    = 1,  /* ¿ ? */
    bus_Fleeing     = 2,  /* the progressive tense is meaningful, this is a transitory state */
    bus_Uninvolved  = 3,  /* ~ "can not engage" used for 'Floating Island', Transports, etc.; included in 'Flee'; EoC, set to bus_Active; */
    bus_Dead        = 4,  /* ¿ ? */
    bus_Drained     = 5,  /* ¿ ? */
    bus_Gone        = 6   /* ¿ ? ¿ ~== _UNITS[].wp == 9 ? ¿ excluded from 'Raise Dead' */  /* ~== unsummoned, banished, disintegrated, stoned, cracks called */
};

// s_BATTLE_UNIT.combat_effects
enum e_BATTLE_UNIT_EFFECT
{
    bue_Vertigo           = 0x1,
    bue_Confusion         = 0x2,
    bue_Whirlwind         = 0x4,
    bue_Mind_Storm        = 0x8,
    bue_Shatter           = 0x10,
    bue_Weakness          = 0x20,
    bue_Black_Sleep       = 0x40,
    bue_Warped_Attack     = 0x80,
    bue_Warped_Defense    = 0x100,
    bue_Warped_Resist     = 0x200,
    bue_Mind_Twist        = 0x400,
    bue_Haste             = 0x800,
    bue_Web               = 0x1000,
    bue_Creature_Binding  = 0x2000,
    bue_Possession        = 0x4000,
    bue_NoEffect          = 0x8000
};

// Casting skill a wizard gains for each point of Life Drain damage
#define LIFE_DRAIN_MANA_PER_HIT_POINT  3

// More than figures * hits can ever be
#define NATURAL_HEALER_ALREADY_APPLIED  66

#endif // DEFS_BATTLE_DEFS_H
