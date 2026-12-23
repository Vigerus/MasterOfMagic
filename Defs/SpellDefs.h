// Magic realms, spells, retorts, overland enchantments

#ifndef DEFS_SPELL_DEFS_H
#define DEFS_SPELL_DEFS_H

// Limits
#define NUM_MAGIC_TYPES              5
#define NUM_MAGIC_REALMS             6
#define NUM_SPELLS                   240  // 6 reals, 40 spells each
#define NUM_SPELLS_PER_MAGIC_REALM   40
#define NUM_SPELLS_PER_MAGIC_RARITY  10
#define NUM_RESEARCH_SPELLS          8
#define NUM_SPELLS_PER_PAGE_BIG      4
#define NUM_SPELLS_PER_PAGE_SML      6
#define NUM_SPELLBOOK_DESCRIPTIONS   16

// Not in the order of s_WIZARD.spellranks, that is e_SPELL_BOOK_REALM
enum e_MAGIC_REALM
{
    mr_Chaos    = 0,
    mr_Death    = 1,
    mr_Life     = 2,
    mr_Nature   = 3,
    mr_Sorcery  = 4
};

enum e_SPELL_BOOK_REALM
{
    sbr_NONE     = -1,
    sbr_Nature   =  0,
    sbr_Sorcery  =  1,
    sbr_Chaos    =  2,
    sbr_Life     =  3,
    sbr_Death    =  4,
    sbr_Arcane   =  5
};

enum e_SPELL_BOOK_CATEGORY
{
    sbc_Special      = 0,
    sbc_Summoning    = 1,
    sbc_Enchantment  = 2,
    sbc_City         = 3,
    sbc_Unit         = 4,
    sbc_Combat       = 5,
};

enum e_SPELL_CASTING_CATEGORY
{
    scc_Summoning                     =  0, /* BOTH:    Air Elemental, Angel, Arch Angel, Basilisk, Behemoth, Chaos Spawn, Chimeras, Cockatrices, Colossus, Death Knights, Demon Lord, Djinn, Doom Bat, Earth Elemental, Efreet, Fire Elemental, Fire Giant, Floating Island, Gargoyles, Ghouls, Giant Spiders, Gorgons, Great Drake, Great Wyrm, Guardian Spirit, Hell Hounds, Hydra, Magic Spirit, Nagas, Night Stalker, Phantom Beast, Phantom Warriors, Shadow Demons, Skeletons, Sky Drake, Sprites, Stone Giant, Storm Giant, Unicorns, War Bears, Wraiths */
    scc_Unit_Enchantment              =  1, /* BOTH:    Berserk, Black Channels, Bless, Cloak of Fear, Elemental Armor, Endurance, Flight, Giant Strength, Guardian Wind, Haste, Immolation, Invisibility, Invulnerability, Iron Skin, Lionheart, Magic Immunity, Path Finding, Planar Travel, Regeneration, Resist Elements, Resist Magic, Righteousness, Spell Lock, Stone Skin, True Sight, Water Walking, Wind Walking, Wraith Form */
    scc_City_Enchantment_Positive     =  2, /* BOTH:    Altar of Battle, Astral Gate, Cloud of Shadow, Consecration, Dark Rituals, Earth Gate, Flying Fortress, Gaias Blessing, Heavenly Light, Inspirations, Natures Eye, Prosperity, Stream of Life, Summoning Circle, Wall of Darkness, Wall of Fire */
    scc_City_Enchantment_Negative     =  3, /* OVER:    Chaos Rift, Cursed Lands, Evil Presence, Famine, Pestilence */
    scc_Direct_Damage_Fixed           =  4, /* BOTH:    Doom Bolt, Fire Storm, Ice Storm, Star Fires, Warp Lightning */
    scc_Special_Spell                 =  5, /* BOTH:    Animate Dead, Black Wind, Call The Void, Change Terrain, Chaos Channels, Corruption, Cracks Call, Death Wish, Disrupt, Earth Lore, Earth to Mud, Earthquake, Enchant Road, Great Unsummoning, Healing, Incarnation, Lycanthropy, Magic Vortex, Move Fortress, Natures Cures, Plane Shift, Raise Dead, Raise Volcano, Recall Hero, Resurrection, Spell Binding, Spell Of Mastery, Spell Of Return, Spell Ward, Stasis, Summon Champion, Summon Hero, Transmute, Wall of Stone, Warp Creature, Warp Node, Warp Wood, Word of Recall */
    scc_Target_Wizard                 =  6, /* WZRD:    Cruel Unminding, Drain Power, Spell Blast, Subversion */
    /* DNE 7 */
    /* DNE 8*/
    scc_Global_Enchantment            =  9, /* OVER:    Armageddon, Aura of Majesty, Awareness, Chaos Surge, Charm of Life, Crusade, Detect Magic, Doom Mastery, Eternal Night, Evil Omens, Great Wasting, Herb Mastery, Holy Arms, Just Cause, Life Force, Meteor Storms, Natures Awareness, Natures Wrath, Planar Seal, Suppress Magic, Time Stop, Tranquility, Wind Mastery, Zombie Mastery */
    scc_Battlefield_Spell             = 10, /* CMBT:    Black Prayer, Blur, Call Chaos, Call Lightning, Darkness, Death Spell, Entangle, Flame Strike, High Prayer, Holy Word, Mana Leak, Mass Healing, Mass Invisibility, Metal Fires, Prayer, Terror, True Light, Warp Reality, Wrack */
    scc_Crafting_Spell                = 11,
    scc_Combat_Destroy_Unit           = 12, /* CMBT:    Disintegrate, Dispel Evil, Petrify, Word of Death */
    scc_Resistable_Spell              = 13, /* CMBT:    Black Sleep, Confusion, Creature Binding, Vertigo, Weakness */
    scc_Unresistable_Spell            = 14, /* CMBT:    Mind Storm, Web */
    scc_Unit_Enchantment_Normal_Only  = 15, /*          Eldritch Weapon, Flame Blade, Heroism, Holy Armor, Holy Weapon */
    scc_Mundane_Curse                 = 16, /* CMBT:    Possession, Shatter */
    /* DNE */ scc_Infusable_Spell     = 17, /* below, no slider, above, maybe slider */
    scc_Dispels                       = 18, /* CMBT:    Dispel Magic, Dispel Magic True */
    scc_Disenchants                   = 19, /* BOTH:    Disenchant Area, Disenchant True */
    scc_Disjunctions                  = 20, /* OVER:    Disjunction, Disjunction True */
    scc_Combat_Counter_Magic          = 21, /* CMBT:    Counter Magic; in with scc_Battlefield_Spell */
    scc_Direct_Damage_Variable        = 22, /* CMBT:    Fire Bolt, Fireball, Ice Bolt, Life Drain, Lightning Bolt, Psionic Blast */
    scc_Combat_Banish                 = 23  /* CMBT:    Banish */
};

enum e_SPELL_LIST_TYPE
{
    slt_Overland  = 0,
    slt_Combat    = 1,
    slt_Library   = 2
};

#define SPL_HYDRA  111

// Retorts
#define NUM_RETORTS                   18
#define NUM_WIZARD_SPECIAL_ABILITIES  18

enum RETORTS
{
    rtt_Alchemy  = 0,
    rtt_Warlord  = 1,
    rtt_Chaos_Mastery  = 2,
    rtt_Nature_Mastery  = 3,
    rtt_Sorcery_Mastery  = 4,
    rtt_Infernal_Power  = 5,
    rtt_Divine_Power  = 6,
    rtt_Sage_Master  = 7,
    rtt_Channeller  = 8,
    rtt_Myrran  = 9,
    rtt_Archmage  = 10,
    rtt_Mana_Focusing  = 11,
    rtt_Node_Mastery  = 12,
    rtt_Famous  = 13,
    rtt_Runemaster  = 14,
    rtt_Conjurer  = 15,
    rtt_Charismatic  = 16,
    rtt_Artificer  = 17
};

// Overland enchantments
#define NUM_OVERLAND_ENCHANTMENTS  24
#define ETERNAL_NIGHT              0x00
#define EVIL_OMENS                 0x01
#define ZOMBIE_MASTERY             0x02
#define AURA_OF_MAJESTY            0x03
#define WIND_MASTERY               0x04
#define SUPPRESS_MAGIC             0x05
#define TIME_STOP                  0x06
#define NATURES_AWARENESS          0x07
#define NATURES_WRATH              0x08
#define HERB_MASTERY               0x09
#define CHAOS_SURGE                0x0A
#define DOOM_MASTERY               0x0B
#define GREAT_WASTING              0x0C
#define METEOR_STORMS              0x0D
#define ARMAGEDDON                 0x0E
#define TRANQUILITY                0x0F
#define LIFE_FORCE                 0x10
#define CRUSADE                    0x11
#define JUST_CAUSE                 0x12
#define HOLY_ARMS                  0x13
#define PLANAR_SEAL                0x14
#define CHARM_OF_LIFE              0x15
#define DETECT_MAGIC               0x16
#define AWARENESS                  0x17

#endif // DEFS_SPELL_DEFS_H
