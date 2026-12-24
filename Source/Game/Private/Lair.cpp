/*
    Lair

    WIZARDS.EXE
        ovr083

BACKGRND.LBX
    LCONFIRM    lair confirm borde
    LCONFIRM    lair bottom w/butt
    LCONFIRM    lair bottom wo/but

NOTE: IDGI, but the FanDom MoM Wiki uses the term "Encounter Zone"
*/

#include "Allocate.h"
#include "FLIC_Draw.h"
#include "Fields.h"
#include "Fonts.h"
#include "GENDRAW.h"
#include "Graphics.h"
#include "LBX_Load.h"
#include "MOX_DAT.h"  /* _screen_seg */
#include "MOX_SET.h"  /* magic_set */
#include "Util.h"
#include "paragrph.h"
#include "random.h"
#include "SOUND.h"

#include "CITYCALC.h"
#include "City_ovr55.h"
#include "Combat.h"
#include "HIRE.h"
#include "ItemMake.h"
#include "ItemScrn.h"
#include "MainScr.h"
#include "MainScr_Maps.h"
#include "NEXTTURN.h"
#include "Spellbook.h"
#include "Spells128.h"
#include "UNITTYPE.h"
#include "WZD_o059.h"

#include <stdlib.h>

#include "stu_compat.h"

#include "Lair.h"
#include "OldGameBridgeHelpers.h"



// WZD dseg:4AB4                                                 ¿ BEGIN: ovr083 - Strings ?

// WZD dseg:4AE5
char cnst_ZeroString_0[] = "";

// WZD dseg:4B51
char cnst_Reward_Msg_9[] = "s";

// WZD dseg:4AE0
char cnst_Tower[] = "tower";
// WZD dseg:4AE6
char cnst_ChaosNode[] = "chaos node";
// WZD dseg:4AF1
char cnst_NatureNode[] = "nature node";
// WZD dseg:4AFD
char cnst_SorceryNode[] = "sorcery node";
// WZD dseg:4B0A
char cnst_Cave[] = "mysterious cave";
// WZD dseg:4B1A
char cnst_Dungeon[] = "dungeon";
// WZD dseg:4B22
char cnst_AncientTmpl[] = "ancient temple";
// WZD dseg:4B31
char cnst_Keep[] = "abandoned keep";
// WZD dseg:4B40
char cnst_Lair[] = "monster lair";
// WZD dseg:4B4D
char cnst_Ruins[] = "ruins";
// WZD dseg:4B53
char cnst_FallenTmpl[] = "fallen temple";



// WZD dseg:4B61
char cnst_EZ_Indef1[] = "a";
// WZD dseg:4B63
char cnst_EZ_Indef2[] = "an";
// WZD dseg:4B66
char cnst_EZ_Indef3[] = "some";


// WZD dseg:4AB4
char * TBL_EZ_Names[] =
{
    cnst_Tower,
    cnst_ChaosNode,
    cnst_NatureNode,
    cnst_SorceryNode,
    cnst_Cave,
    cnst_Dungeon,
    cnst_AncientTmpl,
    cnst_Keep,
    cnst_Lair,
    cnst_Ruins,
    cnst_FallenTmpl
};

// WZD dseg:4ACA
char * TBL_EZ_Indefinites[] = 
{
    cnst_EZ_Indef1,
    cnst_EZ_Indef1,
    cnst_EZ_Indef1,
    cnst_EZ_Indef1,
    cnst_EZ_Indef1,
    cnst_EZ_Indef1,
    cnst_EZ_Indef2,
    cnst_EZ_Indef2,
    cnst_EZ_Indef1,
    cnst_EZ_Indef3,
    cnst_EZ_Indef1
};


// WZD dseg:4B6B
char music_lbx_file__ovr083[] = "MUSIC";

// WZD dseg:4B71
char cnst_EZ_Msg_1[] = "You have found ";
// WZD dseg:4B7F
char cnst_EZ_Msg_2[] = " ";
// WZD dseg:4B81
char cnst_Dot6[] = ".";

// WZD dseg:4B83
char cnst_EZ_Msg_3[] = "  Scouts have spotted ";
// WZD dseg:4B9A
char cnst_EZ_Msg_4[] = " within the ";
// WZD dseg:4BA7
char cnst_EZ_Msg_5[] = ".  Do you wish to enter?";

// WZD dseg:4BC0
char reload_lbx_file__ovr083[] = "RELOAD";
// WZD dseg:4BC7
char cnst_RESOURCE_File[] = "RESOURCE";

// WZD dseg:4BD0
char cnst_Reward_Msg_1[] = "Inside you find ";
// WZD dseg:4BE1
char cnst_Reward_Msg_2[] = "absolutely nothing";
// WZD dseg:4BF4
char cnst_Reward_Msg_3[] = " gold";
// WZD dseg:4BFA
char cnst_Reward_Msg_4[] = " mana crystals";
// WZD dseg:4C09
char cnst_Reward_Msg_5[] = "a prisoner";
// WZD dseg:4C14
char cnst_Reward_Msg_6[] = " spell";
// WZD dseg:4C1B
char cnst_Reward_Msg_7[] = " spell book";
// WZD dseg:4C27
char cnst_Reward_Msg_8[] = "a retort of ";
// WZD dseg:4C34
char cnst_And[] = " and ";
// WZD dseg:4C3A
char cnst_Comma[] = ", ";

// WZD dseg:4C3D
char cnst_HOTKEY_Y_2[] = "Y";
// WZD dseg:4C3F
char cnst_HOTKEY_N_3[] = "N";
// WZD dseg:4C41
char cnst_HOTKEY_EscE[] = "\x1B";

// WZD dseg:4C43 00                                              db    0

// WZD dseg:4C43                                                 ¿ END: ovr083 - Strings ?



// WZD dseg:C2FC                                                 ¿ BEGIN" ovr083 - Uninitialized Data ?

// WZD dseg:C2FC
char * lair_message_box_text;
// WZD dseg:C2FE
int16_t lair_confirm_buttons_flag;

// WZD dseg:C2FE                                                 ¿ END" ovr083 - Uninitialized Data ?




// WZD o83p05
// drake178: OVL_EZ_Confirm_Entry()
bool Do_Lair_Confirm(const FLairQuestion & question)
{
    int16_t choice;
    int16_t lair_is_node;
    int16_t lair_has_guardians;
    char * UU_temp_string;
    SAMB_ptr lair_confirm_pict;
    int16_t lair_type;  // _SI_

    Set_Mouse_List(1, mouse_list_default);

    lair_type = static_cast<int16_t>(ToIndex(question.Type));

    lair_message_box_text = (char *)Near_Allocate_First(500);

    UU_temp_string = (char *)Near_Allocate_Next(100);

    stu_strcpy(lair_message_box_text, cnst_EZ_Msg_1);  // "You have found"

    stu_strcat(lair_message_box_text, TBL_EZ_Indefinites[lair_type]);

    stu_strcat(lair_message_box_text, cnst_EZ_Msg_2);  // " "

    stu_strcat(lair_message_box_text, TBL_EZ_Names[lair_type]);

    stu_strcat(lair_message_box_text, cnst_Dot6);  // "."


    lair_has_guardians = ST_FALSE;

    if(question.Guard)
    {
        const int guard_type = ToIndex(*question.Guard);

        lair_has_guardians = ST_TRUE;

        stu_strcat(lair_message_box_text, cnst_EZ_Msg_3);  // "  Scouts have spotted "

        if(_unit_type_table[guard_type].Figures == 1)
        {
            stu_strcat(lair_message_box_text, An(*_unit_type_table[guard_type].name));
            stu_strcat(lair_message_box_text, cnst_EZ_Msg_2);
        }

        stu_strcat(lair_message_box_text, *_unit_type_table[guard_type].name);

        stu_strcat(lair_message_box_text, cnst_EZ_Msg_4);  // " within the "

        stu_strcat(lair_message_box_text, TBL_EZ_Names[lair_type]);

        stu_strcat(lair_message_box_text, cnst_EZ_Msg_5);  // ".  Do you wish to enter?"

    }


    // {chaos node, nature node, sorcery node}
    lair_is_node = ST_FALSE;
    if(
        (lair_type > lt_Tower)
        &&
        (lair_type < lt_Cave)
    )
    {
        lair_is_node = ST_TRUE;
    }

    Save_ScreenSeg();

    lair_confirm_pict = LBX_Reload(reload_lbx_file__ovr083, (9 + lair_type), _screen_seg);    // "RELOAD" ... {LAIR, CHAOS, NATURE, WATER, LAIR, LAIR, LAIR, LAIR, LAIR, LAIR, LAIR}

    confirmation_button_yes_seg = LBX_Reload_Next(cnst_RESOURCE_File, 3, _screen_seg);  // "RESOURCE" ... CONFMBUT yes

    confirmation_button_no_seg = LBX_Reload_Next(cnst_RESOURCE_File, 4, _screen_seg);   // "RESOURCE" ... CONFMBUT no

    choice = Lair_Confirm(160, 60, lair_message_box_text, lair_confirm_pict, 0, 0, lair_has_guardians, lair_is_node);

    Restore_ScreenSeg();

    if(lair_has_guardians == ST_FALSE)
    {
        choice = ST_TRUE;
    }

    return (choice == ST_TRUE);
}

// WZD o83p06
/*

*/
void Lair_Treasure_Popup(const FLairReward & reward, int16_t window_y)
{

    char Spell_Name[30] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    int16_t List_Count = 0;
    int16_t lair_item_count = 0;
    SAMB_ptr lair_treasure_notify_pict_seg = 0;
    int16_t amount[3] = { 0, 0, 0 };
    char * Item_Type_Names[3] = { 0, 0, 0 };
    char * temp_string = 0;
    int16_t itr = 0;  // _SI_
    int16_t Total_Rewards = static_cast<int16_t>(reward.PartCount);
    int16_t Reward_Special_Count = static_cast<int16_t>(reward.Specials.size());

    lair_message_box_text = (char *)Near_Allocate_First(500);  // ¿ same size asMoO2  Rescued_Loknar_Popup_() ?

    temp_string = (char *)Near_Allocate_Next(100);

    for(itr = 0; itr < 3; itr++)
    {
        Item_Type_Names[itr] = (char *)Near_Allocate_Next(20);
    }

    // RELOAD.LBX, 20  020  TREASUR2������������������������
    lair_treasure_notify_pict_seg = LBX_Reload(reload_lbx_file__ovr083, 20, _screen_seg);

    stu_strcpy(lair_message_box_text, cnst_Reward_Msg_1);  // "Inside you find "

    // BUG:  ¿ should be if nothing else something ?
    if(Total_Rewards < 1)
    {
        stu_strcat(lair_message_box_text, cnst_Reward_Msg_2);  // "absolutely nothing"
    }

    List_Count = 0;

    /* OGBUG  '> 1': a treasure of exactly 1 gold is granted  but not listed */
    if(reward.Gold > 1)
    {
        Add_Comma_Or_And(&List_Count, Total_Rewards, lair_message_box_text);
        stu_itoa(reward.Gold, temp_string, 10);
        stu_strcat(lair_message_box_text, temp_string);
        stu_strcat(lair_message_box_text, cnst_Reward_Msg_3);  // " gold"
    }

    /* OGBUG  '> 1': a treasure of exactly 1 mana is granted  but not listed */
    if(reward.Mana > 1)
    {
        Add_Comma_Or_And(&List_Count, Total_Rewards, lair_message_box_text);
        stu_itoa(reward.Mana, temp_string, 10);
        stu_strcat(lair_message_box_text, temp_string);
        stu_strcat(lair_message_box_text, cnst_Reward_Msg_4);  // " mana crystals"
    }

    if(reward.Prisoner)
    {
        Add_Comma_Or_And(&List_Count, Total_Rewards, lair_message_box_text);
        stu_strcat(lair_message_box_text, cnst_Reward_Msg_5);  // "a prisoner"
    }

    if(reward.Spell)
    {
        Add_Comma_Or_And(&List_Count, Total_Rewards, lair_message_box_text);
        stu_strcpy(Spell_Name, spell_data_table[ToIndex(*reward.Spell)].name);
        stu_strcat(lair_message_box_text, An(Spell_Name));
        stu_strcat(lair_message_box_text, cnst_EZ_Msg_2);  // " "
        stu_strcat(lair_message_box_text, Spell_Name);
        stu_strcat(lair_message_box_text, cnst_Reward_Msg_6);  // " spell"
    }

    if(Reward_Special_Count > 0)
    {
        amount[0] = 1;
        amount[1] = 1;
        if(Reward_Special_Count > 1)
        {
            if(reward.Specials[0] == reward.Specials[1])
            {
                amount[0] = 2;
                amount[1] = -1;
                Reward_Special_Count--;
                Total_Rewards--;
            }
        }

        for(itr = 0; itr < Reward_Special_Count; itr++)
        {
            Add_Comma_Or_And(&List_Count, Total_Rewards, lair_message_box_text);
            const FSpecialReward & special = reward.Specials[static_cast<size_t>(itr)];
            if(special.BookRealm != sbr_NONE)
            {
                stu_itoa(amount[itr], temp_string, 10);
                stu_strcat(lair_message_box_text, temp_string);
                stu_strcat(lair_message_box_text, cnst_EZ_Msg_2);
                stu_strcat(lair_message_box_text, rtn16[special.BookRealm]);
                stu_strcat(lair_message_box_text, cnst_Reward_Msg_7);  // " spell book"
                if(amount[itr] > 1)
                {
                    stu_strcat(lair_message_box_text, cnst_Reward_Msg_9);
                }
            }
            else
            {
                stu_strcat(lair_message_box_text, cnst_Reward_Msg_8);  // "a retort of "
                stu_strcat(lair_message_box_text, _wizard_abilities_names[ToIndex(special.Retort)]);
            }
        }
    }


    lair_item_count = static_cast<int16_t>(reward.Items.size());

    if(lair_item_count > 0)
    {
        amount[0] = -1;
        amount[1] = -1;
        amount[2] = -1;

        for(itr = 0; itr < lair_item_count; itr++)
        {
            amount[itr] = 1;
            stu_strcpy(Item_Type_Names[itr], Get_Item_Type_Name(OldGameBridge::ToItemSlot(reward.Items[static_cast<size_t>(itr)])));
        }

        /* CLAUDE */  /* asm loc_6DDB8 .. loc_6DE34: same-type items are merged into one entry, and each merged-away entry takes one off Total_Rewards */
        if(amount[1] != -1)
        {
            if(stu_stricmp(Item_Type_Names[0], Item_Type_Names[1]) == 0)
            {
                amount[0]++;
                amount[1] = -1;
            }
        }
        if(amount[2] != -1)
        {
            if(stu_stricmp(Item_Type_Names[0], Item_Type_Names[2]) == 0)
            {
                amount[0]++;
                amount[2] = -1;
            }
        }
        if(
            (amount[1] != -1)
            &&
            (amount[2] != -1)
        )
        {
            if(stu_stricmp(Item_Type_Names[1], Item_Type_Names[2]) == 0)
            {
                amount[1]++;
                amount[2] = -1;
            }
        }
        for(itr = 0; itr < lair_item_count; itr++)
        {
            if(amount[itr] == -1)
            {
                Total_Rewards--;
            }
        }

        for(itr = 0; itr < lair_item_count; itr++)
        {
            if(amount[itr] != -1)
            {
                Add_Comma_Or_And(&List_Count, Total_Rewards, lair_message_box_text);
                if(amount[itr] > 1)
                {
                    stu_itoa(amount[itr], temp_string, 10);
                    stu_strcat(lair_message_box_text, temp_string);
                    stu_strcat(lair_message_box_text, cnst_EZ_Msg_2);  // " "
                    stu_strcat(lair_message_box_text, Item_Type_Names[itr]);
                    stu_strcat(lair_message_box_text, cnst_Reward_Msg_9);
                }
                else
                {
                    stu_strcpy(temp_string, Item_Type_Names[itr]);
                    stu_strcat(lair_message_box_text, An(temp_string));
                    stu_strcat(lair_message_box_text, cnst_EZ_Msg_2);  // " "
                    stu_strcat(lair_message_box_text, temp_string);
                }
            }
        }
    }


    stu_strcat(lair_message_box_text, cnst_Dot6);

    Notify1(190, window_y, 3, lair_message_box_text, 0, lair_treasure_notify_pict_seg, 2, 8, 0, 0, 0, 2, 0); 

}


// WZD o83p08
void Add_Comma_Or_And(int16_t * size, int16_t count, char * list)
{
    *size = (*size + 1);
    if(*size == count)
    {
        if(*size > 1)
        {
            stu_strcat(list, " and ");
        }
    }
    else
    {
        if(*size > 1)
        {
            stu_strcat(list, ", ");
        }
    }
}


// WZD o83p09
// MoO2  Module: DIP-SCRN  An_()  Address: 01:0001DE17
/*
    https://owl.purdue.edu/owl/general_writing/grammar/articles_a_versus_an.html

...a and an are different forms of the same word, the indefinite article that often precedes a noun.
     a is used before a noun that starts with a consonant sound.
    an is used before a noun that starts with a vowel sound.

Maybe, probably, the string optimizer made this look crazy.
In MoO2, it's just "an" and "a" strings, with a check for language set to English.
*/
char * An(char * word)
{
    char * an;
    char * a;
    char * indefinite_article_string;  // DNE in Dasm

    an = cnst_EZ_Indef2;      // "an"
    a = cnst_EZ_Indef1;  // "a"

    switch(word[0])
    {
        case 'A':
        case 'a':
        case 'E':
        case 'e':
        case 'I':
        case 'i':
        case 'O':
        case 'o':
        case 'U':
        case 'u':
        {
            indefinite_article_string = an;
        } break;
        default:
        {
            indefinite_article_string = a;
        } break;
    }

    return indefinite_article_string;
    
}


// WZD o83p11
// drake178: OVL_EZ_Confirm_Dlg();
// OON XREF: Lair_Confirm()
/*

sets notify_pict1_x,y but then sets and uses message_box_x,y
*/
int16_t Lair_Confirm(int16_t UU_lair_confirm_start_x, int16_t UU_lair_confirm_start_y, char * lair_message_box_text, SAMB_ptr lair_confirm_pict, int16_t UU_lair_confirm_pict_x, int16_t UU_lair_confirm_pict_y, int16_t lair_has_guardians, int16_t lair_is_node)
{
    int16_t choice;
    int16_t Label_Ctrl_Index;  // TODO  rename  ¿ other generic mouse click cancel fields ?
    int16_t hotkey_ESC;
    int16_t no_button;
    int16_t yes_button;
    int16_t leave_screen;
    int16_t Box_Height;  // TODO  rename
    int16_t max_para_height;
    int16_t tmp_text_y2;  // _SI_
    int16_t input_field_idx;  // _DI_

    Save_Alias_Colors();

    Set_Font_Colors_15(0, COL_Dialog_Text);

    Copy_On_To_Off_Page();

    Load_Palette_From_Animation(lair_confirm_pict);

    Apply_Palette();

    message_box_text = lair_message_box_text;

    lair_confirm_buttons_flag = lair_has_guardians;

    notify_pict1 = lair_confirm_pict;

    notify_pict1_x = UU_lair_confirm_pict_x;

    notify_pict1_y = UU_lair_confirm_pict_y;

    notify_color_slide = lair_is_node;

    /* OGBUG  the asm pushes only 15, 4, 4 (`add sp, 6`): Set_Font_Style()'s color3 is the caller's stack word, not 0 */
    Set_Font_Style(4, 4, 15, ST_NULL);

    Set_Paragraph_Exclusion_Area(0, 0, 57, 45);

    max_para_height = Get_Paragraph_Max_Height(166, message_box_text);

    Box_Height = (34 + max_para_height);

    message_box_x = 68;

    message_box_y = ((SCREEN_HEIGHT - Box_Height) / 2);

    tmp_text_y2 = max_para_height;
    if(tmp_text_y2 < 70)
    {
        tmp_text_y2 = 75;
    }

    // tmp_text_y2 = tmp_text_y2 + (message_box_y + 6);
    // HACK: tmp_text_y2 is coming up short; not sure where; ¿ miscalc in Get_Paragraph_Max_Height() ?
    tmp_text_y2 = tmp_text_y2 + (message_box_y + 6) + 6;


    Clear_Fields();

    yes_button = -1000;
    no_button = -1000;
    Label_Ctrl_Index = -1000;

    if(lair_confirm_buttons_flag == ST_TRUE)
    {

        // yes_button = Add_Button_Field((message_box_x + 100), (tmp_text_y2 + 5), cnst_ZeroString_0, confirmation_button_yes_seg, cnst_HOTKEY_Y_2, -1);
        yes_button = Add_Button_Field((message_box_x + 100), (tmp_text_y2 + 5), cnst_ZeroString_0, confirmation_button_yes_seg, "Y", -1);

        // no_buttom = Add_Button_Field((message_box_x + 17), (tmp_text_y2 + 5), cnst_ZeroString_0, confirmation_button_no_seg, cnst_HOTKEY_N_3, -1);
        no_button = Add_Button_Field((message_box_x + 17), (tmp_text_y2 + 5), cnst_ZeroString_0, confirmation_button_no_seg, "N", -1);

        // Label_Ctrl_Index = Add_Hidden_Field(message_box_x, message_box_y, (message_box_x + 184), (tmp_text_y2 + 28), cnst_ZeroString_0, -1);
        Label_Ctrl_Index = Add_Hidden_Field(message_box_x, message_box_y, (message_box_x + 184), (tmp_text_y2 + 28), "", -1);

    }

    // hotkey_ESC = Add_Hidden_Field(SCREEN_XMIN, SCREEN_YMIN, SCREEN_XMAX, SCREEN_YMAX, cnst_HOTKEY_EscE, -1);
    hotkey_ESC = Add_Hidden_Field(SCREEN_XMIN, SCREEN_YMIN, SCREEN_XMAX, SCREEN_YMAX, "\x1B", -1);

    Assign_Auto_Function(Lair_Confirm_Draw, 1);


    choice = ST_TRUE;

    leave_screen = ST_FALSE;

    while(leave_screen == ST_FALSE)
    {

        input_field_idx = abs(Get_Input());

        if(
            (input_field_idx == -1) ||
            (input_field_idx == no_button) ||
            (input_field_idx == hotkey_ESC)
        )
        {
            leave_screen = ST_TRUE;
            choice = ST_FALSE;
        }

        if(input_field_idx == yes_button)
        {
            leave_screen = ST_TRUE;
            choice = ST_TRUE;
        }

        Lair_Confirm_Draw();
        PageFlip_FX();
    }

    Deactivate_Auto_Function();
    Clear_Fields();
    Restore_Alias_Colors();
    Reset_Window();
    Reset_Paragraph_Exclusions();

    return choice;
}

// WZD o83p12
// drake178: OVL_DrawEZConfirm();
// OON XREF: Lair_Confirm()
void Lair_Confirm_Draw(void)
{
    int16_t max_para_height;
    int16_t tmp_text_y2; // _SI_

    Set_Font_Style(4, 4, 15, ST_NULL);

    Set_Paragraph_Exclusion_Area(0, 0, 57, 45);

    max_para_height = Get_Paragraph_Max_Height(166, message_box_text);

    Reset_Paragraph_Exclusions();

    Set_Page_Off();

    tmp_text_y2 = max_para_height;

    if(tmp_text_y2 < 70)
    {
        tmp_text_y2 = 75;
    }

    // tmp_text_y2 = tmp_text_y2 + (message_box_y + 6);
    // HACK: tmp_text_y2 is coming up short; not sure where; ¿ miscalc in Get_Paragraph_Max_Height() ?
    tmp_text_y2 = tmp_text_y2 + (message_box_y + 6) + 6;

    Set_Window(SCREEN_XMIN, SCREEN_YMIN, SCREEN_XMAX, tmp_text_y2);

    Clipped_Draw(message_box_x, message_box_y, lair_confirm_border_seg);

    Reset_Window();

    Draw((message_box_x + 7), (message_box_y + 7), notify_pict1);

    if(lair_confirm_buttons_flag != ST_FALSE)
    {
        Draw(message_box_x, tmp_text_y2, lair_bottom_with_button_seg);
    }
    else
    {
        Draw(message_box_x, tmp_text_y2, lair_bottom_without_button_seg);
    }

    Set_Font_Colors_15(4, COL_ConfirmShadows);

    Set_Font_Style(4, 15, 15, ST_NULL);

    Set_Font_LF(2);

    Set_Paragraph_Exclusion_Area(message_box_x, message_box_y, (message_box_x + 58), (message_box_y + 55));

    Print_Paragraph((message_box_x + 10), (message_box_y + 11), 166, message_box_text, 0);

    Set_Paragraph_Exclusion_Area(message_box_x, message_box_y, (message_box_x + 57), (message_box_y + 55));

    Print_Paragraph((message_box_x + 9), (message_box_y + 11), 166, message_box_text, 0);

    Set_Alias_Color(18);

    Set_Font_Colors_15(4, COL_Dialog_Text);

    Set_Font_Style(4, 4, 15, ST_NULL);

    Set_Font_LF(2);

    Set_Paragraph_Exclusion_Area(message_box_x, message_box_y, (message_box_x + 57), (message_box_y + 55));

    Print_Paragraph((message_box_x + 9), (message_box_y + 10), 166, message_box_text, 0);

    if(notify_color_slide == ST_TRUE)
    {
        // TODO  VGA_SlideColors(247, 8, notify_color_slide_cycle);
        Rotate_Palette_Colors(247, 8, notify_color_slide_cycle);
        notify_color_slide_cycle = ((notify_color_slide_cycle + 1) % 8);
    }

}


