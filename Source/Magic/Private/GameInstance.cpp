#include "GameInstance.h"

#include "STU_LOG.h"

#include "FLIC_Draw.h"
#include "Fonts.h"
#include "Graphics.h"
#include "LBX_Load.h"
#include "LOADSAVE.h"
#include "MOM_DAT.h"
#include "MOX_DEF.h"
#include "MOX_SET.h"
#include "MOX_T4.h"
#include "random.h"
#include "SOUND.h"

#include "CREDITS.h"
#include "INTRO.h"
#include "LOADER.h"
#include "MOM_SCR.h"
#include "OldGameData.h"

#include "Magic_Init.h"

FGameInstance::FGameInstance(FStartOptions InOptions)
    : Options(std::move(InOptions))
{
    Init_Engine();

    Data.UnitTypes = OldGameBridge::MakeUnitTypeTable();
    Data.HeroTypes = OldGameBridge::MakeHeroTypeTable();
    Data.Spells = OldGameBridge::MakeSpellTable();
    Data.Items = OldGameBridge::MakeItemTables();
    Data.Towns = OldGameBridge::MakeTownTables();
}


int FGameInstance::Run()
{
    ShowIntro();

    if(!Options.LoadFileName.empty())
    {
        // The same way as --continue. Load_SAVE_GAM() takes this name instead of SAVE9.GAM, once.
        g_load_save_gam_name_override = Options.LoadFileName.c_str();
        LOG_INFO(LOG_CAT_LOADSAVE, "[--load] \"%s\"", g_load_save_gam_name_override);
        current_screen = scr_Continue;
    }
    else
    {
        current_screen = Options.bContinue ? scr_Continue : scr_Main_Menu_Screen;
    }

    Session = OldGameBridge::CreateSession(Data, OldGameBridge::ReadSettings(), Get_Random_Seed());
    OldGameBridge::Connect(Session.get());

    Screen_Control();

    OldGameBridge::Connect(nullptr);
    Session.reset();
    return 0;
}


// The logos, and the music of the main menu
void FGameInstance::ShowIntro()
{
    if(!Options.bSkipIntro && !Options.bContinue && Options.LoadFileName.empty())
    {
        Draw_Logos();
    }

    Init_Credits();

    CLS();
    CLS_ON();
    const SAMB_ptr Music = LBX_Load(music_lbx__main, MUSIC_Main_Menu);
    if(magic_set.background_music == ST_TRUE)
    {
        Play_Sound(Music, lbxload_entry_length);
    }
    Load_Palette(0, ST_UNDEFINED, 0);
    Apply_Palette();
}
