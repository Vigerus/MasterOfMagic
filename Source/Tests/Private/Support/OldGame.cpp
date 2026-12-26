#include "Support/OldGame.h"

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <set>
#include <sstream>
#include <string>
#include <system_error>
#include <vector>

#include <gtest/gtest.h>

#include "stu_compat.h"
#include "STU_GRAF.h"
#include "STU_LOG.h"

#include "Platform.h"
#include "Platform_Keys.h"
#include <SDL3/SDL.h>

#include "Buildings.h"
#include "CityEnchantments.h"
#include "Fields.h"
#include "LBX_Load.h"
#include "LOADSAVE.h"
#include "MOM_DAT.h"
#include "Mouse.h"
#include "MOX2.h"
#include "MOX_DAT.h"
#include "MOX_DEF.h"
#include "MOX_SET.h"
#include "random.h"

#include "CREDITS.h"
#include "INITGAME.h"
#include "LOADER.h"
#include "LoadScr.h"
#include "Magic_Init.h"
#include "MainScr.h"
#include "MainScr_Maps.h"
#include "ISession.h"
#include "MAPGEN.h"
#include "NewGame.h"
#include "NEXTTURN.h"
#include "OldGameBridge.h"
#include "OldGameTowns.h"
#include "SPLMASTR.h"
#include "WZD_o059.h"

#include "Support/Hash.h"

// Without a header in the old code.
extern SAMB_ptr newgame_BUILDWOR_map_build_bar_seg;
extern char newgame_lbx_file__ovr050[];
extern uint32_t RNG_AI_Turn_Seed;

namespace
{

bool bIsStarted = false;
FStaticData StaticData;
std::unique_ptr<ISession> Session;      // the old code plays with it, as in the program
uint32_t SnapshotRandom = 0;

// The parts of a save, in order. See Save_SAVE_GAM().
struct FSavePart
{
    const char * Name;
    size_t Size;
};

constexpr std::array SaveParts =
{
    FSavePart{"heroes", 2520}, FSavePart{"counts", 16}, FSavePart{"wizards", 7344}, FSavePart{"terrain", 9600},
    FSavePart{"connections", 384}, FSavePart{"landmasses", 4800}, FSavePart{"nodes", 1440}, FSavePart{"fortresses", 24},
    FSavePart{"towers", 24}, FSavePart{"lairs", 2448}, FSavePart{"items", 6900}, FSavePart{"cities", 11400},
    FSavePart{"units", 32288}, FSavePart{"specials", 4800}, FSavePart{"explored", 4800}, FSavePart{"movecosts", 28800},
    FSavePart{"events", 100}, FSavePart{"squareflags", 4800}, FSavePart{"rest", 0}
};

// Set while a screen is shown for CaptureScreen().
constexpr int FramesBeforeCapture = 4;
bool bIsCapturing = false;
bool bLeavesByQuitting = false;
int FrameCount = 0;
uint64_t CapturedHash = 0;

// Set by UseWindows().
bool bUsesWindows = false;
std::vector<FInput> WindowInputs;
size_t WindowInputCount = 0;
std::ostringstream WindowText;
uint64_t LastPicture = 0;
std::set<uint64_t> MovingPictures;
uint64_t LastChange = 0;         // milliseconds of the virtual clock
uint64_t LastNewPicture = 0;
uint64_t LastInput = 0;
int FramesPerPicture = 0;       // 0 waits until the picture stands still
int FramesSincePicture = 0;
int SavedPictureCount = 0;

uint64_t HashPicture()
{
    // The item window does not cover the top two rows. The name of the item at the pointer leaves traces there, depending on the time.
    constexpr size_t Unsteady = 2 * PLATFORM_SCREEN_WIDTH;
    return HashBytes(video_page_buffer[1 - draw_page_num] + Unsteady, (PLATFORM_SCREEN_WIDTH * PLATFORM_SCREEN_HEIGHT) - Unsteady);
}

void Click(int16_t X, int16_t Y)
{
    int WindowX = 0;
    int WindowY = 0;
    Platform_Game_To_Window(X, Y, &WindowX, &WindowY);
    Set_Pointer_Position(X, Y);
    Platform_Set_Synthetic_Mouse_Button(ST_LEFT_BUTTON);
    User_Mouse_Handler(ST_LEFT_BUTTON, static_cast<int16_t>(WindowX), static_cast<int16_t>(WindowY));
}

// To look at what a test has recorded: a BMP file for every picture, in the folder MAGIC_SAVE_PICTURES of the environment.
void SavePicture()
{
    const char * Folder = std::getenv("MAGIC_SAVE_PICTURES");
    if(Folder == nullptr)
    {
        return;
    }

    constexpr uint32_t PixelsAt = 14 + 40 + (256 * 4);
    constexpr uint32_t PixelCount = PLATFORM_SCREEN_WIDTH * PLATFORM_SCREEN_HEIGHT;
    std::vector<char> Data = {'B', 'M'};
    const auto Add = [&Data](uint32_t Value, int ByteCount)
    {
        for(int Byte = 0; Byte < ByteCount; Byte++)
        {
            Data.push_back(static_cast<char>((Value >> (8 * Byte)) & 0xFF));
        }
    };
    Add(PixelsAt + PixelCount, 4);
    Add(0, 4);
    Add(PixelsAt, 4);
    Add(40, 4);
    Add(PLATFORM_SCREEN_WIDTH, 4);
    Add(PLATFORM_SCREEN_HEIGHT, 4);
    Add(1, 2);
    Add(8, 2);
    for(int Unused = 0; Unused < 6; Unused++)
    {
        Add(0, 4);
    }
    for(int Color = 0; Color < 256; Color++)
    {
        const uint8_t * Entry = current_palette + (3 * Color);      // 6 bits per channel
        Add((uint32_t{Entry[2]} << 2) | (uint32_t{Entry[1]} << 10) | (uint32_t{Entry[0]} << 18), 4);
    }
    const uint8_t * Page = video_page_buffer[1 - draw_page_num];
    for(int Row = PLATFORM_SCREEN_HEIGHT - 1; Row >= 0; Row--)
    {
        const uint8_t * Pixels = Page + (Row * PLATFORM_SCREEN_WIDTH);
        Data.insert(Data.end(), Pixels, Pixels + PLATFORM_SCREEN_WIDTH);
    }

    std::filesystem::create_directories(Folder);
    const std::string Name = std::to_string(1000 + SavedPictureCount) + ".bmp";
    SavedPictureCount++;
    std::ofstream File(std::filesystem::path(Folder) / Name, std::ios::binary);
    File.write(Data.data(), static_cast<std::streamsize>(Data.size()));
}

void GiveNextInput()
{
    const FInput Input = (WindowInputCount < WindowInputs.size()) ? WindowInputs[WindowInputCount] : FInput{27};
    WindowInputCount++;
    if(Input.Key == 12)
    {
        SDL_Event Event = {};
        Event.type = SDL_EVENT_KEY_DOWN;
        Event.key.scancode = SDL_SCANCODE_RETURN;
        Event.key.key = SDLK_RETURN;
        Event.key.down = true;
        SDL_PushEvent(&Event);
    }
    else if(Input.Key == 0)
    {
        Click(Input.X, Input.Y);
    }
    else
    {
        const int Key = (Input.Key == 27) ? int{MOX_KEY_ESCAPE} : ((Input.Key == 13) ? int{MOX_KEY_ENTER} : int{MOX_KEY_UNKNOWN});
        Platform_Keyboard_Buffer_Add_Key_Press(Key, 0, Input.Key);
    }
}

void UseNextMovingWindow()
{
    // A question does not close with Esc. One that nobody expected must not stop the test forever.
    constexpr FInput Escape{27};
    constexpr FInput No{'N'};
    FramesSincePicture++;
    if(FramesSincePicture < FramesPerPicture)
    {
        return;
    }
    FramesSincePicture = 0;
    if(WindowInputCount == WindowInputs.size())
    {
        WindowInputs.push_back(((WindowInputs.size() % 2) == 0) ? Escape : No);
    }
    WindowText << "picture " << ToHex(HashPicture()) << "\n";
    SavePicture();
    GiveNextInput();
}

void UseNextWindow()
{
    constexpr uint64_t StandsStill = 400;
    constexpr uint64_t AfterFading = 1000;
    constexpr uint64_t NothingNew = 1500;

    const uint64_t Picture = HashPicture();
    const uint64_t Now = Platform_Get_Millies();
    if(Picture != LastPicture)
    {
        LastPicture = Picture;
        LastChange = Now;
    }
    if((Now - LastInput < AfterFading) || MovingPictures.insert(Picture).second)
    {
        LastNewPicture = Now;
    }
    const bool bStandsStill = (Now - LastChange >= StandsStill);
    if(!bStandsStill && (Now - LastNewPicture < NothingNew))
    {
        return;
    }
    LastChange = Now;
    LastInput = Now;

    if(bStandsStill)
    {
        WindowText << "picture " << ToHex(Picture) << "\n";
    }
    else
    {
        const std::vector<uint64_t> All(MovingPictures.begin(), MovingPictures.end());
        WindowText << "moving, " << All.size() << " pictures " << ToHex(HashBytes(All.data(), All.size() * sizeof(uint64_t))) << "\n";
    }
    MovingPictures.clear();
    SavePicture();
    GiveNextInput();
}

// Some windows close on "cancelled", others on their field with the hotkey Esc, so it alternates between the two.
void OnFrame()
{
    Platform_Sleep_Millies(10);     // some windows draw without waiting
    if(bUsesWindows)
    {
        if(FramesPerPicture > 0)
        {
            UseNextMovingWindow();
            return;
        }
        UseNextWindow();
        return;
    }
    if(bIsCapturing && (++FrameCount <= FramesBeforeCapture))
    {
        const uint8_t * Page = video_page_buffer[1 - draw_page_num];
        std::vector<uint8_t> Picture(Page, Page + (PLATFORM_SCREEN_WIDTH * PLATFORM_SCREEN_HEIGHT));
        Picture.insert(Picture.end(), current_palette, current_palette + 768);
        CapturedHash = HashBytes(Picture.data(), Picture.size());
        return;
    }
    if(bIsCapturing && bLeavesByQuitting)
    {
        quit_game_flag = ST_TRUE;
        return;
    }

    static bool bCancels = false;
    bCancels = !bCancels;
    mouse_cancel_disabled = bCancels ? ST_FALSE : ST_TRUE;
    Platform_Keyboard_Buffer_Add_Key_Press(MOX_KEY_ESCAPE, 0, 27);
}

std::filesystem::path MakeUserDir()
{
    // One for each test, so that several can run at once. The names of parameters have a slash.
    const testing::TestInfo * Test = testing::UnitTest::GetInstance()->current_test_info();
    std::string Name = (Test != nullptr) ? (std::string(Test->test_suite_name()) + "." + Test->name()) : "Other";
    std::replace(Name.begin(), Name.end(), '/', '_');
    return std::filesystem::path("TestData") / Name;
}

const std::filesystem::path & UserDir()
{
    static const std::filesystem::path Folder = MakeUserDir();      // still needed when the test is over
    return Folder;
}

void Startup()
{
    if(bIsStarted)
    {
        return;
    }
    bIsStarted = true;

    std::filesystem::create_directories(UserDir());
    const std::string UserDirName = UserDir().string();
    STU_Log_Set_Base_Dir(UserDirName.c_str());
    STU_Log_Startup("Magic.ini");
    STU_GRAF_Set_User_Data_Dir(UserDirName.c_str());

    static char VideoDriver[] = "SDL_VIDEODRIVER=dummy";
    static char AudioDriver[] = "SDL_AUDIODRIVER=dummy";
    stu_putenv(VideoDriver);
    stu_putenv(AudioDriver);

    Platform_Use_Virtual_Clock();
    Startup_Platform();
    // In the order of the program (FGameInstance)
    Init_Engine();
    StaticData = OldGameBridge::MakeStaticData();
    Session = OldGameBridge::CreateSession(StaticData, FGameSettings(), 1);
    OldGameBridge::Connect(Session.get());
    Init_Credits();
    Load_WZD_Resources_Once();
    Platform_Register_Frame_Callback(OnFrame);
}

// What does not belong to the world, so it must not depend on what ran before.
void SetSettings()
{
    magic_set.sound_effects = ST_FALSE;
    magic_set.background_music = ST_FALSE;
    magic_set.event_music = ST_FALSE;
    magic_set.city_spell_events = ST_FALSE;
    magic_set.overland_spell_events = ST_FALSE;
    magic_set.summoning_events = ST_FALSE;
    magic_set.end_of_turn_summary = ST_FALSE;
    magic_set.random_events = ST_TRUE;
    magic_set.strategic_combat_only = ST_TRUE;
    magic_set.enemy_moves = ST_FALSE;
    magic_set.enemy_spells = ST_FALSE;
    magic_set.spell_animations = ST_FALSE;
    magic_set.movement_animations = ST_FALSE;
}

} // namespace


const char * FOldGame::ReasonToSkip()
{
    if(bIsStarted)
    {
        return "the old code can play only one game per process, run this test alone or with ctest";
    }

    STU_GRAF_Set_Settings_Ini("Magic.ini");
    STU_GRAF_Init(STU_GRAF_PLAYER);

    FILE * File = STU_GRAF_Open_Asset("WIZARDS.LBX", "rb");
    if(File == nullptr)
    {
        return "the original game files are not in Original";
    }
    fclose(File);
    return nullptr;
}


void FOldGame::StartNewWorld(uint32_t Seed)
{
    Startup();

    _landsize = 1;
    _magic = 1;
    _difficulty = 3;
    _num_players = 5;
    magic_set.LandSize = 1;
    magic_set.MagicPower = 1;
    magic_set.Difficulty = 3;
    magic_set.Opponents = 4;

    Set_Random_Seed(Seed);
    Human_Player_Wizard_Profile(0);
    NEWG_Clicked_Race = ToIndex(ERace::HighMan);
    _players[0].banner_id = 0;
    Randomize_Book_Heights();
    newgame_BUILDWOR_map_build_bar_seg = LBX_Load(newgame_lbx_file__ovr050, 53);
    Init_New_Game();
    Initialize_Events();
    Init_Runtime();

    Save_SAVE_GAM(8);
    LoadSave("SAVE9.GAM", Seed);
}


void FOldGame::LoadSave(const std::string & FileName, uint32_t Seed)
{
    Startup();

    g_load_save_gam_name_override = FileName.c_str();
    Load_SAVE_GAM(ST_UNDEFINED);
    SetSettings();
    _cmd_line_seed2 = static_cast<int32_t>(Seed);  // Loading takes a seed from the clock without it.
    Loaded_Game_Update();
    _cmd_line_seed2 = 0;
    Set_Random_Seed(Seed);
    RNG_AI_Turn_Seed = Seed;
    m_magic_winner_idx = ST_UNDEFINED;
    magic_master_idx = ST_UNDEFINED;
    g_conquest_winner_idx = ST_UNDEFINED;
    _given_chance_to_rename_home_city = ST_TRUE;
}


// As Next_Turn_Proc(), without the messages.
void FOldGame::PlayTurn()
{
    // Some windows have to be clicked away, so the human never gets them: no spell is finished, and nobody offers anything to the poor.
    _players[HUMAN_PLAYER_IDX].researching_spell_idx = ToIndex(ESpell::SpellOfMastery);
    _players[HUMAN_PLAYER_IDX].research_cost_remaining = 30000;
    _players[HUMAN_PLAYER_IDX].gold_reserve = 0;

    Delete_Dead_Units();
    All_Units_In_Towers();
    Next_Turn_Calc();
    Delete_Dead_Units();
    All_Units_In_Towers();
    g_bldg_msg_ctr = 0;
    Update_Units_MvsSts();
}


void FOldGame::TakeSnapshot()
{
    Save_SAVE_GAM(ST_UNDEFINED);
    std::filesystem::copy_file(UserDir() / "SAVETEST.GAM", UserDir() / "SNAPSHOT.GAM", std::filesystem::copy_options::overwrite_existing);
    SnapshotRandom = Get_Random_Seed();
}


void FOldGame::RestoreSnapshot()
{
    g_load_save_gam_name_override = "SNAPSHOT.GAM";
    Load_SAVE_GAM(ST_UNDEFINED);
    OldGameBridge::TakeOverGame();
    Set_Random_Seed(SnapshotRandom);
}


std::string FOldGame::DescribeWorld()
{
    std::ostringstream Text;

    Text << "turn " << _turn << " random " << Get_Random_Seed() << " units " << _units << " cities " << _cities << "\n";
    for(int Index = 0; Index < _num_players; Index++)
    {
        const s_WIZARD & Wizard = _players[Index];
        Text << "wizard " << Index << " gold " << Wizard.gold_reserve << " mana " << Wizard.mana_reserve
            << " fame " << Wizard.fame << " skill " << Wizard.spell_casting_skill << "\n";
    }

    Save_SAVE_GAM(ST_UNDEFINED);
    std::ifstream File(UserDir() / "SAVETEST.GAM", std::ios::binary);
    const std::vector<char> Data((std::istreambuf_iterator<char>(File)), std::istreambuf_iterator<char>());

    size_t Position = 0;
    for(const FSavePart & Part : SaveParts)
    {
        const size_t Size = (Part.Size != 0) ? Part.Size : (Data.size() - Position);
        Text << Part.Name << " " << ToHex(HashBytes(Data.data() + Position, Size)) << "\n";
        Position += Size;
    }

    return Text.str();
}


uint64_t FOldGame::CaptureScreen(void (*ShowScreen)(), bool bLeaveByQuitting)
{
    bLeavesByQuitting = bLeaveByQuitting;
    bIsCapturing = true;
    FrameCount = 0;
    CapturedHash = 0;
    ShowScreen();
    bIsCapturing = false;
    quit_game_flag = ST_FALSE;
    return CapturedHash;
}


std::string FOldGame::UseWindows(const std::function<void()> & Run, const std::vector<FInput> & Inputs, int FramesPerInput)
{
    // The glow of magic things does not move here, or a window opened over them would show it in any state.
    for(auto & Phases : enchantment_outline_colors)
    {
        for(auto & Phase : Phases)
        {
            std::copy(std::begin(Phases[0]), std::end(Phases[0]), std::begin(Phase));
        }
    }

    WindowInputs = Inputs;
    WindowInputCount = 0;
    FramesPerPicture = FramesPerInput;
    FramesSincePicture = 0;
    WindowText.str({});
    LastPicture = 0;
    MovingPictures.clear();
    LastChange = Platform_Get_Millies();
    LastNewPicture = LastChange;
    LastInput = LastChange;
    mouse_cancel_disabled = ST_TRUE;

    bUsesWindows = true;
    Run();
    bUsesWindows = false;
    return WindowText.str();
}


void FOldGame::GrowOneTown(int Slot)
{
    for(int Other = 0; Other < _cities; Other++)
    {
        s_CITY & Town = _CITIES[Other];
        const bool bIsOutpost = (Town.population == 0);
        Town.Pop_10s = bIsOutpost ? 5 : 50;
        for(const ECityEnchantment Enchantment : {ECityEnchantment::Pestilence, ECityEnchantment::Consecration, ECityEnchantment::StreamOfLife,
            ECityEnchantment::ChaosRift, ECityEnchantment::GaiasBlessing, ECityEnchantment::Nightshade})
        {
            Town.enchantments[ToIndex(Enchantment)] = 0;
        }
        if(Other != Slot)
        {
            Town.construction = ToIndex(EBuilding::TradeGoods);
        }
    }
    OldGameBridge::GrowTowns();
}


void FOldGame::Shutdown()
{
    if(bIsStarted)
    {
        Shutdown_Platform();
        STU_Log_Shutdown();
        bIsStarted = false;
        if(testing::UnitTest::GetInstance()->Passed())
        {
            std::error_code Ignored;
            std::filesystem::remove_all(UserDir(), Ignored);
        }
    }
}
