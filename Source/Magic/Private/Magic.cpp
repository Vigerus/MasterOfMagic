#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#endif

#ifdef WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

#include "stu_compat.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "AI_METRICS.h"
#include "STU_BRAK.h"
#include "STU_DBG.h"
#include "STU_GRAF.h"
#include "STU_LOG.h"
#include "STU_TST.h" 
#include "STU_WRLD.h"

#include "capture.h"
#include "ConfigMom.h"
#include "DosFile.h"
#include "EMS.h"
#include "EXIT.h"
#include "Fields.h"
#include "Fonts.h"
#include "Graphics.h"
#include "LBX_Load.h"
#include "LOADSAVE.h"
#include "MOX_BASE.h"
#include "MOM_DAT.h"
#include "MOX_DEF.h"
#include "MOX_SET.h"
#include "MOX_T4.h"
#include "MOX_TYPE.h"
#include "random.h"
#include "MOX2.h"
#include "SOUND.h"
#include "Timer.h"

#include "ALLOC.h"
#include "CREDITS.h"
#include "Init.h"
#include "INTRO.h"
#include "LOADER.h"
#include "MOM_SCR.h"
#include "Settings.h"

#include "Platform.h"
#include "Platform_Perf.h"  /* Perf_Init() -- performance capture gate */
#include "Platform_Replay.h"
#include "Platform_Capture.h"
#include "Platform_Viewport.h"  /* [Video] scale-mode names, for Magic.ini */
#include "Settings_Ini.h"
#include "GameInstance.h"
#include "Magic_Init.h"
#include "Automation_Driver.h"  /* Automation_Driver_Frame() */

/* We have our own main(). */
#ifdef _WIN32
#define SDL_MAIN_HANDLED
#include <SDL3/SDL_main.h>
#endif

int MOM_main(const FStartOptions & Options);
void Startup_Platform(void);
void Shutdown_Platform(void);

#ifdef STU_VALGRIND
int16_t remom_start_id;
// make Valgrind says something else, maybe
void Report_Startup_Platform(void)
{
    // TODO  make this use a C StdLib random function - `remom_start_id = Random(42);`
    LOG_INFO(LOG_CAT_REMOM, "ReMoM: Starting up platform layer...  (%d)", remom_start_id);
}
#endif

#ifdef STU_DEBUG
/* CLAUDE */
/**
 * Print and log the current working directory.
 */
static void Debug_Print_Working_Directory(void)
{
    char working_directory[4096];
    const char * platform_name;

#if defined(_WIN32)
    platform_name = "Win32";
#elif defined(__APPLE__)
    platform_name = "macOS";
#elif defined(__linux__)
    platform_name = "Linux";
#else
    platform_name = "Unknown";
#endif

#ifdef _WIN32
    char buffer[MAX_PATH] = { 0 };
    if(GetCurrentDirectoryA(MAX_PATH, buffer) != 0)
    {
        LOG_INFO(LOG_CAT_REMOM, "GetCurrentDirectoryA(): %s", buffer);
    }
#endif

    if(stu_getcwd(working_directory, sizeof(working_directory)) != NULL)
    {
        LOG_INFO(LOG_CAT_REMOM, "CWD (%s): %s", platform_name, working_directory);
        LOG_DEBUG(LOG_CAT_GENERAL, "CWD (%s): %s", platform_name, working_directory);
    }
    else
    {
        LOG_INFO(LOG_CAT_REMOM, "FATAL: stu_getcwd()");
        LOG_INFO(LOG_CAT_REMOM, "FATAL: stu_getcwd() failed");
        LOG_DEBUG(LOG_CAT_GENERAL, "FATAL: stu_getcwd() failed");
        stu_debugbreak();
    }
}
#endif



/* CLAUDE: Callback for replay field hit-test logging.
   Registered with the replay system so Replay.c doesn't need to include Fields.h. */
static void Replay_Log_Field_Hit(void *log, int mouse_x, int mouse_y)
{
    FILE *fp = (FILE *)log;
    int fi;
    for(fi = 0; fi < fields_count; fi++)
    {
        if(mouse_x >= p_fields[fi].x1 && mouse_x <= p_fields[fi].x2 && mouse_y >= p_fields[fi].y1 && mouse_y <= p_fields[fi].y2)
        {
            fprintf(fp, "  field[%d]=(%d,%d)-(%d,%d)", fi, p_fields[fi].x1, p_fields[fi].y1, p_fields[fi].x2, p_fields[fi].y2);
#if STU_CLOG
            /* CLAUDE 2026-07-22: stamp the field's Add_* origin (basename:line) — the join
               key into the field catalog / HMS alias table for rmr2hms naming. */
            {
                const char *origin_file = STU_CLOG_Field_Origin_File((int16_t)fi);
                if(origin_file[0] != '\0') { fprintf(fp, "@%s:%ld", origin_file, (long)STU_CLOG_Field_Origin_Line((int16_t)fi)); }
            }
#endif
            break;
        }
    }
#if STU_CLOG
    /* CLAUDE: drawing catalog -- the most recently drawn sprite under the click (PLAN-Draw-Catalog.md section 4) */
    {
        char draw_hit[64];
        if(STU_CLOG_Draw_Hit((int16_t)mouse_x, (int16_t)mouse_y, draw_hit, sizeof(draw_hit)) != 0) { fprintf(fp, "  draw=%s", draw_hit); }
    }
#endif
}



/**
 * @brief Main entry point of the ReMoM application.
 * 
 * @param argc The number of command-line arguments passed to the program.
 * @param argv An array of pointers to null-terminated strings representing the command-line arguments.
 *             argv[0] typically contains the program name.
 * 
 * @return int Exit status code. Typically returns 0 on success and non-zero on failure.
 */
// int SDL_main(int argc, char* argv[])
int main(int argc, char * argv[])
{
    FStartOptions start_options;
    const char * settings_ini_path = NULL;  /* CLAUDE: the Magic.ini in effect (PLAN-ReMoM-Ini.md) */

#ifdef STU_VALGRIND
    Report_Startup_Platform();
#endif

#ifdef STU_DEBUG
#ifdef _WIN32
    int itr = 0;
#endif
#endif

    /* Route player logs to the per-user state dir (XDG_STATE_HOME/ReMoM etc.)
       instead of the CWD.  The resolver is standalone (no STU_GRAF_Init needed)
       and creates the dir; hand it to STU_LOG before startup.  DeMoM / tests /
       matchup never do this, so they keep logging to the CWD.  REMOM_LOG_DIR
       overrides; an unwritable dir falls back to the CWD. */
    /* CLAUDE: Magic.ini [Paths] log_dir wins over the per-user state dir.  The ini is a dev/modder
       template that is NOT bundled for players, so a repo build (which has the staged ini) logs next
       to the executable while an installed game keeps %LOCALAPPDATA%\Magic\logs.  Config declaring
       intent, not the binary sniffing its environment.  Full precedence, unchanged otherwise:
       REMOM_LOG_DIR (env) -> [Paths] log_dir -> per-user state dir -> CWD. */
    /* CLAUDE: every setting below comes from the one Magic.ini in effect (PLAN-ReMoM-Ini.md): the one next to the program if there
       is one, else the config folder's, created if missing.  Found, created and updated here, before logging -- it says where the
       log goes.  NULL when there is none: everything keeps its default. */
    Settings_Ini_Startup();
    settings_ini_path = Settings_Ini_Path();
    {
        char ini_log_dir[1024];
        char log_state_dir[1024];

        if(STU_GRAF_Read_Ini_Value(settings_ini_path, "Paths", "log_dir", ini_log_dir, sizeof(ini_log_dir)) && (ini_log_dir[0] != '\0'))
        {
            STU_Log_Set_Base_Dir(ini_log_dir);
        }
        else if(STU_GRAF_User_State_Dir(log_state_dir, sizeof(log_state_dir)))
        {
            STU_Log_Set_Base_Dir(log_state_dir);
        }
    }

    STU_Log_Startup(settings_ini_path);
    Settings_Ini_Log();

    /* CLAUDE: install crash reporting right after logging exists.  The handler flushes STU_LOG
       before reporting -- the log is buffered, so an abort otherwise discards the whole run's log.
       Catches abort()/failed assertions as well as CPU faults; see STU/src/STU_BRAK.h. */
    STU_BRAK_Install();
    TRACE_ENTER();

    /* CLAUDE: performance capture.  Must come AFTER STU_Log_Startup() so the .fwv header can record
       the severity/CALL_TRACE state the capture ran under -- numbers taken with tracing on measure
       the logger, not the game.  No-ops unless REMOM_PERF (or the REMOM_INPUT_METRICS alias) is
       set, and records nothing unless the build has PERF_INSTRUMENT.  Shutdown runs via atexit(). */
    Perf_Init(
              "SDL3",
#ifdef STU_DEBUG
              "Debug"
#else
              "Release"
#endif
              );

    /* Resolve the game-data search path (env -> exe-dir -> CWD) before any
       asset load, so the installed / portable player boots without a manual cd. */
    STU_GRAF_Set_Settings_Ini(settings_ini_path);
    STU_GRAF_Init(STU_GRAF_PLAYER);

    /* CLAUDE: Magic.ini [Paths] save_dir overrides the per-user *data* dir (saves, MAGIC.SET).
       Same reasoning as log_dir above: a repo build has the staged ini and keeps its saves next to
       the executable; a player's install has no ini and keeps %APPDATA%\Magic.  Set after
       STU_GRAF_Init so it survives the profile selection, and well before any save is opened. */
    {
        char ini_save_dir[1024];
        if(STU_GRAF_Read_Ini_Value(settings_ini_path, "Paths", "save_dir", ini_save_dir, sizeof(ini_save_dir)) && (ini_save_dir[0] != '\0'))
        {
            STU_GRAF_Set_User_Data_Dir(ini_save_dir);
        }
    }

#ifdef STU_DEBUG
    AI_Metrics_Startup();
#endif


#ifdef STU_DEBUG
#ifdef _WIN32
    AllocConsole();
    AttachConsole(GetCurrentProcessId());
    HWND Handle = GetConsoleWindow();
    #pragma warning(suppress : 6031)  // Return value ignored: 'called-function' could return unexpected value
    freopen("CON", "w", stdout);
    #pragma warning(suppress : 6031)  // Return value ignored: 'called-function' could return unexpected value
    freopen("CON", "w", stderr);

//     // https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/freopen-wfreopen?view=msvc-170
//     FILE *stream;
//     // Reassign "stderr" to "freopen.out":
//     stream = freopen( "freopen.out", "w", stderr ); // C4996
//     // Note: freopen is deprecated; consider using freopen_s instead
//     if( stream == NULL )
//         fprintf( stdout, "error on freopen\n" );
//     else
//     {
//         fprintf( stdout, "successfully reassigned\n" );
//         fflush( stdout );
//         fprintf( stream, "This will go to the file 'freopen.out'\n" );
//         fclose( stream );
//     }
//     system( "type freopen.out" );

    printf("Hello from the console!");
#endif
#endif

#ifdef STU_DEBUG
#ifdef _WIN32
    LOG_INFO(LOG_CAT_REMOM, "argc: %d", argc);
    LOG_DEBUG(LOG_CAT_GENERAL, "argc: %d", argc);
    for(itr = 0; itr < argc; itr++)
    {
        LOG_INFO(LOG_CAT_REMOM, "argv[%d]: %s", itr, argv[itr]);
        LOG_DEBUG(LOG_CAT_GENERAL, "argv[%d]: %s", itr, argv[itr]);
    }
#endif
#endif

#ifdef STU_DEBUG
    Debug_Print_Working_Directory();
#endif

    /* CLAUDE: MoO2 pattern -- shared CLI parser sets _cmd_line_* globals
       (currently --seed only; flags will migrate over incrementally). */
    Check_Command_Line_Parameters_(argc, argv);

    /* --offscreen: set SDL video driver to offscreen before SDL init (--headless, its old name, is kept as an alias for older scripts).
       Must be parsed before Startup_Platform() so the environment variable
       takes effect. */
    {
        int argi;
        for (argi = 1; argi < argc; argi++)
        {
            if((stu_strcmp(argv[argi], "--offscreen") == 0) || (stu_strcmp(argv[argi], "--headless") == 0))
            {
                stu_putenv("SDL_VIDEODRIVER=offscreen");
                LOG_INFO(LOG_CAT_REMOM, "[offscreen] SDL video driver set to offscreen");
                break;
            }
        }
    }

    /* Fail soft if the game data isn't present: show a clear, actionable
       message and exit *before* creating a window (no blank-window flash). */
    if(Preflight_Game_Data() != 0)
    {
        return 1;
    }

    /* --orig-files forces a refresh of the writable per-user files from the
       originals (backing up any existing copies); otherwise it's a first-run
       copy-if-absent of CONFIG.MOM / MAGIC.SET / SAVE1-9.GAM into the user-data
       dir so the engine reads/writes its own copies (the install stays
       read-only).  PLAYER only -- both are no-ops for DeMoM. */
    {
        int argi;
        int orig_files = 0;
        for(argi = 1; argi < argc; argi++)
        {
            if(stu_strcmp(argv[argi], "--orig-files") == 0)
            {
                orig_files = 1;
                break;
            }
        }
        if(orig_files)
        {
            Reseed_User_Files();
        }
        else
        {
            Seed_User_Files();
        }
    }

    /* Non-blocking: warn (once) if the installed data doesn't match a supported
       v1.31 distribution.  Silent no-op until the embedded manifest is authored
       (STU/src/lbx_manifest.c, generated by the lbx_hashes tool). */
    Check_Data_Compat();

    /* CLAUDE: Magic.ini [Video] -- the window state to start in (PLAN-Fullscreen.md phase 6), how the image is scaled (phase 3), and
       the shape it is shown at (PLAN-Aspect-Ratio.md phase 11).
       Read from the Magic.ini in effect (PLAN-ReMoM-Ini.md), like every other setting.  The defaults here must match the ones
       src/Settings_Ini.c writes into a player's file.
       Read before Startup_Platform(), which creates the window. A missing key keeps the default; a value that is not understood is
       logged and the default is used, so a typo never stops the game from starting. */
    {
        char ini_value[64];
        const char * video_ini_paths[1] = { settings_ini_path };
        const char * video_key_names[4] = { "startup_window", "scale_mode", "aspect_ratio", "monitor" };
        const char * video_key_sources[4] = { NULL, NULL, NULL, NULL };
        char video_key_values[4][64];
        int video_ini_index;
        int video_key_index;
        int startup_window = VIEWPORT_WINDOW_STATE_FULLSCREEN;
        int scale_mode = VIEWPORT_SCALE_MODE_INTEGER;
        int pixel_aspect = VIEWPORT_PIXEL_ASPECT_SQUARE;
        int monitor = PLATFORM_VIDEO_MONITOR_AUTO;

        for(video_key_index = 0; video_key_index < 4; video_key_index++)
        {
            video_key_values[video_key_index][0] = '\0';
            for(video_ini_index = 0; video_ini_index < 1; video_ini_index++)
            {
                if(
                    (video_ini_paths[video_ini_index] != NULL) &&
                    STU_GRAF_Read_Ini_Value(video_ini_paths[video_ini_index], "Video", video_key_names[video_key_index], ini_value, sizeof(ini_value)) &&
                    (ini_value[0] != '\0')
                )
                {
                    strcpy(video_key_values[video_key_index], ini_value);
                    video_key_sources[video_key_index] = video_ini_paths[video_ini_index];
                    break;
                }
            }
        }

        if(video_key_sources[0] != NULL)
        {
            if(Viewport_Window_State_From_Name(video_key_values[0], &startup_window) == 0)
            {
                LOG_WARN(LOG_CAT_REMOM, "%s [Video] startup_window = \"%s\" is not windowed or fullscreen -- using fullscreen", video_key_sources[0], video_key_values[0]);
            }
        }
        if(video_key_sources[1] != NULL)
        {
            if(Viewport_Scale_Mode_From_Name(video_key_values[1], &scale_mode) == 0)
            {
                LOG_WARN(LOG_CAT_REMOM, "%s [Video] scale_mode = \"%s\" is not integer, fit_nearest or fit_sharp_bilinear -- using integer", video_key_sources[1], video_key_values[1]);
            }
        }
        if(video_key_sources[2] != NULL)
        {
            if(Viewport_Aspect_Ratio_From_Name(video_key_values[2], &pixel_aspect) == 0)
            {
                LOG_WARN(LOG_CAT_REMOM, "%s [Video] aspect_ratio = \"%s\" is not 16:10 or 4:3 -- using 16:10", video_key_sources[2], video_key_values[2]);
            }
        }
        /* [Video] monitor = auto | N (issue #31): the display to start on, numbered as the log's "display [N]" lines (0 = the first). */
        if(video_key_sources[3] != NULL)
        {
            char * monitor_end = NULL;
            long monitor_value = strtol(video_key_values[3], &monitor_end, 10);
            if(stu_stricmp(video_key_values[3], "auto") == 0)
            {
                monitor = PLATFORM_VIDEO_MONITOR_AUTO;
            }
            else if((monitor_end != video_key_values[3]) && (*monitor_end == '\0') && (monitor_value >= 0) && (monitor_value <= 63))
            {
                monitor = (int)monitor_value;
            }
            else
            {
                LOG_WARN(LOG_CAT_REMOM, "%s [Video] monitor = \"%s\" is not auto or a display number (0, 1, ...) -- using auto", video_key_sources[3], video_key_values[3]);
            }
        }
        Platform_Set_Video_Settings(startup_window, scale_mode, pixel_aspect);
        Platform_Set_Video_Monitor(monitor);
        LOG_INFO(LOG_CAT_REMOM, "[Video] startup_window = %s (%s), scale_mode = %s (%s), aspect_ratio = %s (%s), monitor = %s (%s)", Viewport_Window_State_Name(startup_window), (video_key_sources[0] != NULL) ? video_key_sources[0] : "default", Viewport_Scale_Mode_Name(scale_mode), (video_key_sources[1] != NULL) ? video_key_sources[1] : "default", Viewport_Aspect_Ratio_Name(pixel_aspect), (video_key_sources[2] != NULL) ? video_key_sources[2] : "default", (monitor == PLATFORM_VIDEO_MONITOR_AUTO) ? "auto" : video_key_values[3], (video_key_sources[3] != NULL) ? video_key_sources[3] : "default");
    }

    /* CLAUDE: Magic.ini [Mouse] mouse_speed (GitHub issue #30), in percent; 100 (the default) changes nothing. Read before
       Startup_Platform(), like [Video]: the backend decides at its first cursor update how the cursor is drawn. A value that is not
       understood is logged and the default is used. The default must match the one src/Settings_Ini.c writes. */
    {
        char ini_value[64];
        int mouse_speed = VIEWPORT_MOUSE_SPEED_DEFAULT;
        const char * mouse_speed_source = NULL;

        if((settings_ini_path != NULL) && STU_GRAF_Read_Ini_Value(settings_ini_path, "Mouse", "mouse_speed", ini_value, sizeof(ini_value)) && (ini_value[0] != '\0'))
        {
            if(Viewport_Mouse_Speed_From_Text(ini_value, &mouse_speed) != 0)
            {
                mouse_speed_source = settings_ini_path;
            }
            else
            {
                LOG_WARN(LOG_CAT_REMOM, "%s [Mouse] mouse_speed = \"%s\" is not a whole number from %d to %d -- using %d", settings_ini_path, ini_value, VIEWPORT_MOUSE_SPEED_MIN, VIEWPORT_MOUSE_SPEED_MAX, VIEWPORT_MOUSE_SPEED_DEFAULT);
            }
        }
        Platform_Set_Mouse_Speed(mouse_speed);
        LOG_INFO(LOG_CAT_REMOM, "[Mouse] mouse_speed = %d (%s)", mouse_speed, (mouse_speed_source != NULL) ? mouse_speed_source : "default");
    }

    LOG_INFO(LOG_CAT_REMOM, "DEBUG: [%s, %d]: BEFORE: Startup_Platform()", __FILE__, __LINE__);
    LOG_DEBUG(LOG_CAT_GENERAL, "DEBUG: [%s, %d]: BEFORE: Startup_Platform()", __FILE__, __LINE__);

    Startup_Platform();

    LOG_INFO(LOG_CAT_REMOM, "DEBUG: [%s, %d]: AFTER: Startup_Platform()", __FILE__, __LINE__);
    LOG_DEBUG(LOG_CAT_GENERAL, "DEBUG: [%s, %d]: AFTER: Startup_Platform()", __FILE__, __LINE__);


    /* CLAUDE: Register engine callbacks for replay before parsing CLI flags. */
    Platform_Replay_Register_Random_Seed_Callbacks(Get_Random_Seed, Set_Random_Seed);
    Platform_Replay_Register_Field_Log_Callback(Replay_Log_Field_Hit);

    /* CLAUDE: Record, Replay, and Startup Mode CLI flags. */
    {
        /* The original skipped the logos with "MAGIC.EXE JENNY". */
        start_options.bSkipIntro = (argc > 1) && (strcmp(argv[1], "JENNY") == 0);

        int argi;
        /* CLAUDE: --capture is collected across the whole loop (so --capture-fps may appear on
           either side of it) and started once, after parsing.  See
           doc/@AI_Plans/PRD-Scripted-Demo-Capture.md. */
        const char * capture_dir = NULL;
        int capture_fps = 0;
        for(argi = 1; argi < argc; argi++)
        {
            if(stu_strcmp(argv[argi], "--capture") == 0 && (argi + 1) < argc)
            {

                LOG_INFO(LOG_CAT_REMOM, "DEBUG: [%s, %d]: --capture flag detected", __FILE__, __LINE__);

                argi++;
                capture_dir = argv[argi];
                continue;
            }
            else if(stu_strcmp(argv[argi], "--capture-fps") == 0 && (argi + 1) < argc)
            {

                LOG_INFO(LOG_CAT_REMOM, "DEBUG: [%s, %d]: --capture-fps flag detected", __FILE__, __LINE__);

                argi++;
                capture_fps = atoi(argv[argi]);
                continue;
            }

            if(stu_strcmp(argv[argi], "--record") == 0 && (argi + 1) < argc)
            {

                LOG_INFO(LOG_CAT_REMOM, "DEBUG: [%s, %d]: --record flag detected", __FILE__, __LINE__);
                LOG_DEBUG(LOG_CAT_GENERAL, "DEBUG: [%s, %d]: --record flag detected", __FILE__, __LINE__);
                LOG_TRACE(LOG_CAT_GENERAL, "DEBUG: [%s, %d]: --record flag detected", __FILE__, __LINE__);

                argi++;
                Platform_Record_Start(argv[argi]);
            }
            else if(stu_strcmp(argv[argi], "--replay") == 0 && (argi + 1) < argc)
            {

                LOG_INFO(LOG_CAT_REMOM, "DEBUG: [%s, %d]: --replay flag detected", __FILE__, __LINE__);
                LOG_DEBUG(LOG_CAT_GENERAL, "DEBUG: [%s, %d]: --replay flag detected", __FILE__, __LINE__);
                LOG_TRACE(LOG_CAT_GENERAL, "DEBUG: [%s, %d]: --replay flag detected", __FILE__, __LINE__);

                argi++;
                Platform_Replay_Start(argv[argi]);
            }
            else if(stu_strcmp(argv[argi], "--continue") == 0)
            {

                LOG_INFO(LOG_CAT_REMOM, "DEBUG: [%s, %d]: --continue flag detected", __FILE__, __LINE__);
                LOG_DEBUG(LOG_CAT_GENERAL, "DEBUG: [%s, %d]: --continue flag detected", __FILE__, __LINE__);
                LOG_TRACE(LOG_CAT_GENERAL, "DEBUG: [%s, %d]: --continue flag detected", __FILE__, __LINE__);

                start_options.bContinue = true;
            }
            else if(stu_strcmp(argv[argi], "--load") == 0 && (argi + 1) < argc)
            {

                LOG_INFO(LOG_CAT_REMOM, "DEBUG: [%s, %d]: --load flag detected", __FILE__, __LINE__);
                LOG_DEBUG(LOG_CAT_GENERAL, "DEBUG: [%s, %d]: --load flag detected", __FILE__, __LINE__);
                LOG_TRACE(LOG_CAT_GENERAL, "DEBUG: [%s, %d]: --load flag detected", __FILE__, __LINE__);

                argi++;
                start_options.LoadFileName = argv[argi];
                LOG_INFO(LOG_CAT_REMOM, "[ReMoM] CLI: --load \"%s\"", argv[argi]);
            }
            else if(stu_strcmp(argv[argi], "--patch") == 0 && (argi + 1) < argc)
            {
                /* CLAUDE: --patch <name> selects a scenario for TST_Patch_Game_Data(), which runs
                   from Loaded_Game_Update() after every save load.  Ships in Release and is inert
                   unless named here -- see doc/@Devel/Scenario-Patching.md. */
                argi++;
                g_tst_patch_scenario = argv[argi];
                LOG_INFO(LOG_CAT_REMOM, "[ReMoM] CLI: --patch \"%s\"", g_tst_patch_scenario);
            }
            else if(stu_strcmp(argv[argi], "--demo") == 0)
            {

                LOG_INFO(LOG_CAT_REMOM, "DEBUG: [%s, %d]: --demo flag detected", __FILE__, __LINE__);
                LOG_DEBUG(LOG_CAT_GENERAL, "DEBUG: [%s, %d]: --demo flag detected", __FILE__, __LINE__);
                LOG_TRACE(LOG_CAT_GENERAL, "DEBUG: [%s, %d]: --demo flag detected", __FILE__, __LINE__);

                /* Optional filename: --demo [FILE.RMR], defaults to DEMO.RMR */
                if((argi + 1) < argc && argv[argi + 1][0] != '-')
                {
                    argi++;
                    Platform_Replay_Start(argv[argi]);
                }
                else
                {
                    Platform_Replay_Start("DEMO.RMR");
                }
            }
            else if(strcmp(argv[argi], "--scenario") == 0 && (argi + 1) < argc)
            {

                LOG_INFO(LOG_CAT_REMOM, "DEBUG: [%s, %d]: --scenario flag detected", __FILE__, __LINE__);
                LOG_DEBUG(LOG_CAT_GENERAL, "DEBUG: [%s, %d]: --scenario flag detected", __FILE__, __LINE__);
                LOG_TRACE(LOG_CAT_GENERAL, "DEBUG: [%s, %d]: --scenario flag detected", __FILE__, __LINE__);

                argi++;
                if(Automation_Driver_Load_Scenario(argv[argi]) == 0)
                {
                    Platform_Register_Frame_Callback(Automation_Driver_Frame);
                }
            }
        }

        /* CLAUDE: start capture last, so its t=0 is as close as possible to the first presented
           frame, and register the finalizer -- the game exits through several paths that never
           return here (Exit_With_Message, the endgame Respawn hack), so atexit is what guarantees
           the WAV header and capture_info.txt get written. */
        if(capture_dir != NULL)
        {
            if(Platform_Capture_Start(capture_dir, capture_fps) == 0)
            {
                atexit(Platform_Capture_Stop);
            }
        }
    }

// /* HACK */  #ifdef STU_DEBUG
// /* HACK */      Simulate_World_Map_Generation();
// /* HACK */      Exit_With_Message("Simulated world map generation complete. Exiting.");
// /* HACK */  #else
    MOM_main(start_options);
// /* HACK */  #endif

    /* CLAUDE: Stop any active recording/replay before shutdown. */
    if(Platform_Record_Active())
    {
        Platform_Record_Stop();
    }
    if(Platform_Replay_Active())
    {
        Platform_Replay_Stop();
    }
    Automation_Driver_Shutdown();

    Shutdown_Platform();

#ifdef STU_DEBUG
#ifdef _WIN32
    FreeConsole();
#endif
#endif

#ifdef STU_DEBUG
    AI_Metrics_Shutdown();
#endif

    TRACE_EXIT();
    STU_Log_Shutdown();

    return 0;

}


int MOM_main(const FStartOptions & Options)
{
    FGameInstance Game(Options);
    return Game.Run();
}
