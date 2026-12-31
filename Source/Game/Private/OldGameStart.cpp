#include "OldGameStart.h"

#include "GameSettings.h"

#include "Fields.h"
#include "LOADSAVE.h"
#include "MOM_DAT.h"
#include "MOX_DAT.h"
#include "MOX_T4.h"
#include "STU_GD_MoM.h"
#include "STU_LOG.h"
#include "STU_PRN.h"

#include "Hotseat.h"
#include "INITGAME.h"
#include "LoadScr.h"
#include "MAPGEN.h"
#include "MOM_SCR.h"
#include "NEXTTURN.h"
#include "OldGameWizards.h"
#include "SPLMASTR.h"


void OldGameBridge::StartNewGame(const FGameSettings & Settings)
{
    _difficulty = static_cast<int16_t>(Settings.Difficulty);
    _magic = static_cast<int16_t>(Settings.MagicPower);
    _landsize = static_cast<int16_t>(Settings.LandSize);
    _num_players = static_cast<int16_t>(Settings.PlayerCount);

    const int16_t HumanCount = static_cast<int16_t>(Settings.HumanCount);
    Start_Hotseat(HumanCount);
    Init_New_Game();
    Initialize_Events();
    Init_Runtime();
    Start_Hotseat(HumanCount);      // now their fortresses are there

    Save_SAVE_GAM(ContinueSlot);
    Save_Hotseat(ContinueSlot);
}


int16_t OldGameBridge::LoadGame(int Slot)
{
    if(SAVE_GAM_Is_Supported(static_cast<int16_t>(Slot)) == ST_FALSE)
    {
        g_load_save_gam_name_override = nullptr;
        return SaveNotUsable;
    }

    Load_SAVE_GAM(static_cast<int16_t>(Slot));
    Load_Hotseat(static_cast<int16_t>(Slot));

    /* 300-series: snapshot every save-loaded array right after Load_SAVE_GAM
     * (matches OG's gd_wzd_landmark_probe @ Load_SAVE_GAM on-return). Numbered
     * in save-load order; gaps (303/304/306/312/313) are Phase 2. */
    STU_GD_DO(STU_GD_Dump_Heroes("301_Load_Heroes_H"));  /* CLAUDE */
    STU_GD_DO(STU_GD_Dump_Players("302_Load_Players_P"));  /* CLAUDE */
    STU_GD_DO(STU_GD_Dump_World_Map("303_Load_World_Maps_W"));  /* CLAUDE */
    STU_GD_DO(STU_GD_Dump_Landmasses("304_Load_Landmasses_L"));  /* CLAUDE */
    STU_GD_DO(STU_GD_Dump_Nodes("305_Load_Nodes_N"));  /* CLAUDE */
    STU_GD_DO(STU_GD_Dump_Fortresses("306_Load_Fortresses_F"));  /* CLAUDE */
    STU_GD_DO(STU_GD_Dump_Towers("307_Load_Towers_T"));  /* CLAUDE */
    STU_GD_DO(STU_GD_Dump_Lairs("308_Load_Lairs_L"));  /* CLAUDE */
    STU_GD_DO(STU_GD_Dump_Items("309_Load_Items_I"));  /* CLAUDE */
    STU_GD_DO(STU_GD_Dump_Cities("310_Load_Cities_C"));  /* CLAUDE */
    STU_GD_DO(STU_GD_Dump_Units("311_Load_Units_U"));  /* CLAUDE */
    STU_GD_DO(STU_GD_Dump_Terrain_Specials("312_Load_Terrain_Specials_T"));  /* CLAUDE */
    STU_GD_DO(STU_GD_Dump_Map_Square_Flags("313_Load_Map_Flags_M"));  /* CLAUDE */
    /* 314: _ai_continents is derived AI scratch state, NOT saved data
     * (no loader) -- appended after the 13 canonical load arrays as an
     * at-load in-memory baseline, to compare against 603 (AICWL entry)
     * and 610 (AI_Reevaluate_Continent entry). */
    STU_GD_DO(STU_GD_Dump_AI_Continents("314_Load_Continents"));  /* CLAUDE */

    _players[NEUTRAL_PLAYER_IDX].banner_id = BNR_Brown;
    m_magic_winner_idx = ST_UNDEFINED;
    g_conquest_winner_idx = ST_UNDEFINED;
    Loaded_Game_Update();
    return MOM_NO_ERROR;
}


void OldGameBridge::EnterLoadedGame()
{
#ifdef STU_DEBUG
    Print_Unit_Structure(0);
    LOG_INFO(LOG_CAT_MOM_SCR, "_num_players: %d", _num_players);
    for(int Player = 0; Player < _num_players; Player++)
    {
        const FOldIncome Income = GetIncome(Player);
        LOG_DEBUG(LOG_CAT_GENERAL, "Player: %d, Gold: %d, Food: %d, Mana: %d", Player, Income.Gold, Income.Food, Income.Mana);
    }
#endif

    Enable_Cancel();    // in the game a right-click must reach the screens as -field, the menu turns that off
    current_screen = scr_Main_Screen;
    if(_person_count > 1)
    {
        Hand_Over_Popup(_person_at_screen);
    }
}
