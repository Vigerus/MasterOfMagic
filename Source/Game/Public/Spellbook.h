/*
    WIZARDS.EXE
        ovr117
        ovr118
*/

#ifndef SPELLBOOK_H
#define SPELLBOOK_H

#include "MOX_DEF.h"
#include "MOX_TYPE.h"

#include "MOM_DEF.h"



#ifdef __cplusplus
extern "C" {
#endif



enum e_SPELL_LIBRARY_STATUS
{
    sls_Unknown         = 0,
    sls_Knowable        = 1,
    sls_Known           = 2,
    sls_Researchable    = 3
};


// drake178: BOOK_PAGE
// sizeof:  1Eh  30d
#pragma pack(push)
#pragma pack(2)
struct s_SPELL_BOOK_PAGE
{
    /* 00 */   char title[16];
    /* 10 */   int16_t spell[6];
    /* 1C */   int8_t count;  // 1-byte, signed
    /* 1D */   /* 2-byte alignment padding */
    /* 1E */
};
#pragma pack(pop)

// sizeof:  0Ch  12d
#pragma pack(push)
#pragma pack(2)
struct s_SPELL_DECODE
{
    /* 00 */    int16_t field_0;
    /* 02 */    int16_t field_2;
    /* 04 */    int16_t field_4;
    /* 06 */    int16_t field_6;
    /* 08 */    int16_t field_8;
    /* 0A */    int16_t field_A;
    /* 0C */
};
#pragma pack(pop)



// WZD dseg:9448                                                 ¿ BEGIN: Spellbook (!Screen) - Uninitialized Data ?
// WZD dseg:9448                                                 BEGIN:  ovr118

// WZD dseg:9448
extern int16_t g_first_research_page;

// WZD dseg:944A
extern int16_t g_spellbook_last_left_page;

// WZD dseg:944C
extern int16_t g_combat_spellbook_left_page;

// WZD dseg:944E 00 00                                           dw 0
// WZD dseg:9450 00 00                                           dw 0

// WZD dseg:9452
extern SAMB_ptr _spellbook_small_text;

// WZD dseg:9454
// _spellbook_small_symbols SPBK_ICONS <0>
extern SAMB_ptr _spellbook_small_symbols[NUM_MAGIC_REALMS];

// WZD dseg:9460 00 00                                           _spellbook_big_seg@ dw 0                   ; DATA XREF: GAME_LearnSpellAnim+16Dvw ...
// WZD dseg:9460                                                                                         ; LBXE_LoadReplace into the LBX_Sandbox_Segment
// WZD dseg:9462 00 00                                           dw 0
// WZD dseg:9464 00 00                                           _spellbook_big_right_corner_seg@ dw 0                ; DATA XREF: SBK_PageFlip_Big+79vw ...
// WZD dseg:9466 00 00                                           _spellbook_big_left_corner_seg@ dw 0                ; DATA XREF: SBK_PageFlip_Big+62vw ...

// WZD dseg:9468
extern SAMB_ptr _spellbook_small_right_corner_seg;

// WZD dseg:946A
extern SAMB_ptr _spellbook_small_left_corner_seg;

// WZD dseg:946C
extern SAMB_ptr cityspel_seg;

// WZD dseg:946E
extern SAMB_ptr _spellbook_small_seg;

// WZD dseg:946E                                                 END:  ovr118



// WZD dseg:C8FA                                                 ¿ BEGIN: Spellbook (!Screen) - Uninitialized Data ?
// WZD dseg:C8FA                                                 BEGIN:  ovr117

// WZD dseg:C8FA
extern struct s_SPELL_BOOK_PAGE * m_spellbook_pages;

// WZD dseg:C8FC
extern int16_t g_spellbook_anim_stage;

// WZD dseg:C8FE
// drake178: IMG_SBK_BookRealms@ SPBK_ICONS
extern SAMB_ptr spellbook_symbols_bitm[NUM_MAGIC_REALMS];

// WZD dseg:C90A
// drake178:  the predicted amount of mana that the wizard will
// drake178:  be able to channel into a spell each turn?
// drake178:  (lower of mana+manaperturn and skill+heroskill)
// drake178:  in combat, the highest castable cost
// updated by 'Magic Screen'
extern int16_t g_spellbook_cast_mana_limit;

// WZD dseg:C90C
// drake178: NearAlloc_First!
// PRIVATE  extern SAMB_ptr g_research_income_by_realm;

// WZD dseg:C90E
extern int16_t WIZ_ManaPerTurn;

// WZD dseg:C910
// drake178: 0Dh LBX_Alloc_Space paragraphs (first or next); NOT BIG ENOUGH TO HOLD MORE THAN 104 SPELLS!
// PRIVATE  extern int16_t * m_spellbook_spell_list;

// WZD dseg:C914
extern int16_t m_spellbook_page_count;

// WZD dseg:C916
// drake178: Combat Spells or Sorcery
// PRIVATE  extern int16_t SBK_Group_6_Count;

// WZD dseg:C918
// drake178: Enchantments or Life
// PRIVATE  extern int16_t SBK_Group_5_Count;

// WZD dseg:C91A
// drake178: Unit Spells or Nature
// PRIVATE  extern int16_t SBK_Group_4_Count;

// WZD dseg:C91C
// drake178: City Spells or Death
// PRIVATE  extern int16_t SBK_Group_3_Count;

// WZD dseg:C91E
// drake178: Special Spells or Chaos
// PRIVATE  extern int16_t SBK_Group_2_Count;

// WZD dseg:C920
// drake178: Summoning Spells or Arcane
// PRIVATE  extern int16_t SBK_Group_1_Count;

// WZD dseg:C922
// drake178: apprentice: 0 - choose research; 2 - apprentice book
// drake178: new spell anim: 0 - spell on left; 1 - spell on right
extern int16_t g_spellbook_mode;

// WZD dseg:C924
// drake178: ; set to the index + 1 (into the page) of the spell
// drake178: ; being cast while setting up the spellbook display
// drake178: ; in the apprentice, it is then reset to the page count
// drake178: ; without the research candidates
extern int16_t g_spellbook_left_page;

// WZD dseg:C926
// drake178:  Spell List Count, New Spell Index, ...
extern int16_t GUI_Multipurpose_Int;
extern int16_t m_spell_list_count;  // DNE in Dasm;  uses GUI_Multipurpose_Int

// WZD dseg:C928
extern char * g_spellbook_descriptions[];

// WZD dseg:C968 00 00                                           wizlab_wizard_seg@ dw 0               ; DATA XREF: GAME_NewSpellAnim+1Cvr ...
// WZD dseg:C96A 00 00                                           wizlab_familiar_seg@ dw 0               ; DATA XREF: GAME_NewSpellAnim+3Avr ...
// WZD dseg:C96C 00 00                                           wizlab_blue_column_seg@ dw 0               ; DATA XREF: GAME_NewSpellAnim+4Evr ...
// WZD dseg:C96E 00 00                                           wizlab_podium_seg@ dw 0               ; DATA XREF: GAME_NewSpellAnim+8vr ...
// WZD dseg:C970 00                                              db    0
// WZD dseg:C971 00                                              db    0

// WZD dseg:C971                                                 END:  ovr118



/*
    WIZARDS.EXE  ovr117
*/

// WZD o117p01
void Build_Spell_List(int16_t type, int16_t spell_list[]);

// WZD o117p02
void Combat_Spellbook_Add_Spells_From_Magic_Realm(int16_t * spell_list, int16_t magic_realm);

// WZD o117p03
void Spellbook_Group_Counts(void);

// WZD o117p04
void Build_Spellbook(int16_t spell_list_type, int16_t page_spell_count);

// WZD o117p05
int16_t Player_Spell_Turns_To_Cast(int16_t player_idx, int16_t spell_idx);

// WZD o117p06
int16_t Combat_Spellbook_Build(int16_t caster_idx);

// WZD o117p07
void SmlBook_Compose(struct s_SPELL_BOOK_PAGE spell_book_page, SAMB_ptr spellbook_bitmap);

// WZD o117p08
void Combat_Spellbook_Compose(struct s_SPELL_BOOK_PAGE spell_book_page, SAMB_ptr spellbook_bitmap, int16_t caster_idx);

// WZD o117p09
void SmlBook_Draw(int16_t x, int16_t y);

// WZD o117p10
void Combat_Spellbook_Draw(int16_t x, int16_t y, int16_t caster_idx);

// WZD o117p11
void SmlBook_PageTurn(int16_t turn_type, int16_t combat_flag, int16_t player_idx);

// WZD o117p12
void Spellbook_Add_Page(int16_t Spell_Count, int16_t Grp_Index, char * Title, int16_t Page_Size);

// WZD o117p13
void Spellbook_Add_Group_Pages(int16_t Page_Size);



/*
    WIZARDS.EXE  ovr118
*/

// WZD o118p01
void BigBook_PageTurn(int16_t direction);

// WZD o118p02
void BigBook_Draw(void);

// WZD o118p03
void Learn_Spell_Animation_Draw(void);

// WZD o118p04
void Fill_Black_Draw(void);

// WZD o118p05
void Learn_Spell_Animation_Load(void);

// WZD o118p06
void Learn_Spell_Animation(int16_t spell_idx, int16_t research_flag);

// WZD o118p07
void Learn_Spell_Animation_Decode_Draw(void);

// WZD o118p08
void BigBook_Load_Spell_Descriptions(int16_t page);

// WZD o118p09
void Apprentice_Screen(void);

// WZD o118p10
void BigBook_Compose(int16_t page, SAMB_ptr pict_seg, int16_t flag);

// WZD o118p11
void Spell_Research_Select(void);

// WZD o118p12
void Check_Research_Spell_Is_Known(int16_t fade);



#ifdef __cplusplus
}
#endif


#endif  /* SPELLBOOK_H */
