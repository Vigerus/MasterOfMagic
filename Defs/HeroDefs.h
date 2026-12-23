// Heroes and items

#ifndef DEFS_HERO_DEFS_H
#define DEFS_HERO_DEFS_H

// Heroes
#define NUM_HERO_TYPES        35
#define MIN_HERO_TYPE         0
#define MAX_HERO_TYPE         34
#define NUM_HEROES            6   // "Hero Slots"
#define NUM_HERO_SLOTS        6
#define NUM_HERO_ITEMS        3
#define NUM_HERO_ITEM_SLOTS   3
#define NUM_HERO_SPELL_SLOTS  4
#define VAULT_HERO_SLOT_IDX   6
#define AWARD_HERO_SLOT_IDX   7
#define MAX_LEVEL_HERO        7

enum e_HERO_TYPES
{
    ht_Warrior = 0,
    ht_Archer = 1,
    ht_Battlecaster = 2,
    ht_Mage = 3
};

// Hero levels
#define HL_HERO       0
#define HL_MYRMIDON   1
#define HL_CAPTAIN    2
#define HL_COMMANDER  3
#define HL_CHAMPION   4
#define HL_LORD       5
#define HL_GRANDLORD  6
#define HL_SUPERHERO  7
#define HL_DEMIGOD    8

// Hero abilities
#define HSA_LEADERSHIP     0x00000001
#define HSA_LEADERSHIP2    0x00000002
#define HSA_LEGENDARY      0x00000008
#define HSA_LEGENDARY2     0x00000010
#define HSA_BLADEMASTER    0x00000040
#define HSA_BLADEMASTER2   0x00000080
#define HSA_ARMSMASTER     0x00000200
#define HSA_ARMSMASTER2    0x00000400
#define HSA_CONSTITUTION   0x00001000
#define HSA_CONSTITUTION2  0x00002000
#define HSA_MIGHT          0x00008000
#define HSA_MIGHT2         0x00010000
#define HSA_ARCANE_POWER   0x00040000
#define HSA_ARCANE_POWER2  0x00080000
#define HSA_SAGE           0x00200000
#define HSA_SAGE2          0x00400000
#define HSA_PRAYERMASTER   0x01000000
#define HSA_PRAYERMASTER2  0x02000000
#define HSA_AGILITY2       0x04000000
#define HSA_LUCKY          0x08000000
#define HSA_CHARMED        0x10000000
#define HSA_NOBLE          0x20000000
#define HSA_FEMALE         0x40000000
#define HSA_AGILITY        0x80000000

// The same, as two 16-bit halves
#define HSA_LO_LEADERSHIP     0x0001
#define HSA_LO_LEADERSHIP2    0x0002
#define HSA_LO_LEGENDARY      0x0008
#define HSA_LO_LEGENDARY2     0x0010
#define HSA_LO_BLADEMASTER    0x0040
#define HSA_LO_BLADEMASTER2   0x0080
#define HSA_LO_ARMSMASTER     0x0200
#define HSA_LO_ARMSMASTER2    0x0400
#define HSA_LO_CONSTITUTION   0x1000
#define HSA_LO_CONSTITUTION2  0x2000
#define HSA_LO_MIGHT          0x8000
#define HSA_HI_MIGHT2         0x0001
#define HSA_HI_ARCANE_POWER   0x0004
#define HSA_HI_ARCANE_POWER2  0x0008
#define HSA_HI_SAGE           0x0020
#define HSA_HI_SAGE2          0x0040
#define HSA_HI_PRAYERMASTER   0x0100
#define HSA_HI_PRAYERMASTER2  0x0200
#define HSA_HI_AGILITY2       0x0400
#define HSA_HI_LUCKY          0x0800
#define HSA_HI_CHARMED        0x1000
#define HSA_HI_NOBLE          0x2000
#define HSA_HI_FEMALE         0x4000
#define HSA_HI_AGILITY        0x8000

// Items
#define NUM_ITEMS               138
#define MAX_ITEM_COUNT          137
#define LAST_ACTIVE_ITEM_IDX    132
#define RANDOM_ITEM_IDX         136
#define NUM_PREFAB_ITEMS        250
#define NUM_VAULT_ITEMS         4
#define NUM_VAULT_ITEM_SLOTS    4
#define NUM_ITEM_POWERS         4
#define MAX_ITEM_POWERS         4
#define ITEM_MAX_POWERS         4
#define NUM_ITEM_POWER_RECORDS  67
#define NUM_ITEM_POWER_BASIC    33
#define SZ_ITEM_POWER_RECORD    30
#define SZ_ITEM_POWER_DATA      2010  // Bytes

enum e_ITEM_SLOT_TYPES
{
    ist_Sword_Slot       = 1,  /* Sword Icon                        Axe, Mace or Sword              */
    ist_Bow_Slot         = 2,  /* Bow Icon                          Axe, Bow, Mace or Sword         */
    ist_SwordStaff_Slot  = 3,  /* Staff crossed with Sword Icon     All Weapons                     */
    ist_Staff_Slot       = 4,  /* Staff Icon                        Staff or Wand                   */
    ist_Armor_Slot       = 5,  /* Armor Icon                        Any type of Mail/Armor, Shields */
    ist_Misc_Slot        = 6   /* Ring Icon                         All Miscellaneous Items         */
};

enum e_ITEM_WEAPON_TYPE
{
    it_Sword      = 0,
    it_Mace       = 1,
    it_Axe        = 2,
    it_Bow        = 3,
    it_Staff      = 4,
    it_Wand       = 5,
    it_Misc       = 6,
    it_Shield     = 7,
    it_Chainmail  = 8,
    it_Platemail  = 9
};

enum enum_ITEM_POWER_TYPES
{
    ipt_Attack  = 0,
    ipt_ToHit  = 1,
    ipt_Defense  = 2,
    ipt_SpellSkill  = 3,
    ipt_SpellSave  = 4,
    ipt_Movement  = 5,
    ipt_Resist  = 6,
    ipt_ElementDEF  = 7,
    ipt_MagicDEF  = 8,
    ipt_Special  = 9
};

// _ITEMS[].powers, bit indexes
enum e_ITEM_POWER
{
    ip_Vampiric = 0,
    ip_Guardian_Wind,
    ip_Lightning,
    ip_Cloak_Of_Fear,
    ip_Destruction,
    ip_Wraith_Form,
    ip_Regeneration,
    ip_Pathfinding,
    ip_Water_Walking,
    ip_Resist_Elements,
    ip_Elemental_Armour,
    ip_Chaos,
    ip_Stoning,
    ip_Endurance,
    ip_Haste,
    ip_Invisibility,
    ip_Death,
    ip_Flight,
    ip_Resist_Magic,
    ip_Magic_Immunity,
    ip_Flaming,
    ip_Holy_Avenger,
    ip_True_Sight,
    ip_Phantasmal,
    ip_Power_Drain,
    ip_Bless,
    ip_Lion_Heart,
    ip_Giant_Strength,
    ip_Planar_Travel,
    ip_Merging,
    ip_Righteousness,
    ip_Invulnerability = 31
};

// _ITEMS[].powers, masks
#define IP_VAMPIRIC          0x00000001
#define IP_GUARDIAN_WIND     0x00000002
#define IP_LIGHTNING         0x00000004
#define IP_CLOAK_OF_FEAR     0x00000008
#define IP_DESTRUCTION       0x00000010
#define IP_WRAITH_FORM       0x00000020
#define IP_REGENERATION      0x00000040
#define IP_PATHFINDING       0x00000080
#define IP_WATER_WALKING     0x00000100
#define IP_RESIST_ELEMENTS   0x00000200
#define IP_ELEMENTAL_ARMOUR  0x00000400
#define IP_CHAOS             0x00000800
#define IP_STONING           0x00001000
#define IP_ENDURANCE         0x00002000
#define IP_HASTE             0x00004000
#define IP_INVISIBILITY      0x00008000
#define IP_DEATH             0x00010000
#define IP_FLIGHT            0x00020000
#define IP_RESIST_MAGIC      0x00040000
#define IP_MAGIC_IMMUNITY    0x00080000
#define IP_FLAMING           0x00100000
#define IP_HOLY_AVENGER      0x00200000
#define IP_TRUE_SIGHT        0x00400000
#define IP_PHANTASMAL        0x00800000
#define IP_POWER_DRAIN       0x01000000
#define IP_BLESS             0x02000000
#define IP_LION_HEART        0x04000000
#define IP_GIANT_STRENGTH    0x08000000
#define IP_PLANAR_TRAVEL     0x10000000
#define IP_MERGING           0x20000000
#define IP_RIGHTEOUSNESS     0x40000000
#define IP_INVULNERABILITY   0x80000000

#endif // DEFS_HERO_DEFS_H
