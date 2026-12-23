/*
    Settings_Ini -- the player's Magic.ini (doc/@AI_Plans/PLAN-ReMoM-Ini.md)

    One file is in effect, as a whole:
      - Magic.ini next to the program, if there is one (next to Magic.exe, or next to the .AppImage -- the AppImage launcher
        passes that folder as REMOM_PROGRAM_DIR);
      - otherwise Magic.ini in the config folder (%APPDATA%\Magic\, ~/.config/Magic/), created with every setting commented out
        if it does not exist.
    Each Magic.ini that exists gets the settings it is missing (commented out, after a backup), and Magic_example.ini beside it.

    Player build only. DeMoM and the tests read Magic.ini from the current folder, as before.
*/

#ifndef SETTINGS_INI_H
#define SETTINGS_INI_H

#ifdef __cplusplus
extern "C" {
#endif

extern char MOM_FONT_FILE[];
extern char * GAME_FONT_FILE;
extern char CONFIG_FILE[];
extern char soundfx_lbx__remom[];
extern char introsfx_lbx__remom[];

/* Find, create and update the settings files. Runs before logging starts (the file says where the log goes), so it logs
   nothing itself; call Settings_Ini_Log() once STU_LOG is running. */
void Settings_Ini_Startup(void);

/* The Magic.ini in effect, or NULL if there is none and none could be created (Magic then runs on its defaults). */
const char * Settings_Ini_Path(void);

/* Log what Settings_Ini_Startup() found and did. */
void Settings_Ini_Log(void);

#ifdef __cplusplus
}
#endif

#endif /* SETTINGS_INI_H */
