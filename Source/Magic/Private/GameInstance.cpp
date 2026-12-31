#include "GameInstance.h"

#include <utility>

#include "Platform.h"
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
#include "OldGameStart.h"

#include "Magic_Init.h"

FGameInstance::FGameInstance(FStartOptions InOptions)
    : Options(std::move(InOptions))
{
    Init_Engine();
    Data = OldGameBridge::MakeStaticData();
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

    FNextStep Next = FNextScreen{};
    while(!std::holds_alternative<FQuitProgram>(Next))
    {
        Next = std::visit([this](const auto & Step) { return Handle(Step); }, Next);
    }

    Play(nullptr);
    return 0;
}


FNextStep FGameInstance::Handle(FNextScreen)
{
    return RunOldScreen();
}


FNextStep FGameInstance::Handle(FMainMenu)
{
    Play(nullptr);
    current_screen = scr_Main_Menu_Screen;
    return FNextScreen{};
}


FNextStep FGameInstance::Handle(const FStartGame & Step)
{
    Play(OldGameBridge::CreateSession(Data, Step.Settings, Get_Random_Seed()));
    OldGameBridge::StartNewGame(Step.Settings);
    current_screen = scr_Continue;      // it is saved, and entered like any other save
    return FNextScreen{};
}


FNextStep FGameInstance::Handle(const FLoadGame & Step)
{
    std::unique_ptr<ISession> Before = Play(OldGameBridge::CreateSession(Data, FGameSettings(), Get_Random_Seed()));
    if(OldGameBridge::LoadGame(Step.Slot) != MOM_NO_ERROR)
    {
        Platform_Show_Error("Magic - Load Game", "This save is missing or not from this version of Magic.");
        if(Before == nullptr)
        {
            return FMainMenu{};
        }
        Play(std::move(Before));
        current_screen = scr_Main_Screen;
        return FNextScreen{};
    }

    OldGameBridge::EnterLoadedGame();
    return FNextScreen{};
}


FNextStep FGameInstance::Handle(FQuitProgram)
{
    return FQuitProgram{};
}


std::unique_ptr<ISession> FGameInstance::Play(std::unique_ptr<ISession> NewSession)
{
    OldGameBridge::Connect(NewSession.get());
    return std::exchange(Session, std::move(NewSession));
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
