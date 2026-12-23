#ifndef MAGIC_INIT_H
#define MAGIC_INIT_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Initialize the game engine: drivers, memory, and resources.
 * Must be called after Startup_Platform() and before any game logic.
 */
void Init_Engine(void);

/**
 * Fail-soft check for the presence of the original Master of Magic game data.
 * Resolves a small set of required .LBX files via the STU_GRAF search path.
 * If any are missing, shows a clear, actionable error (GUI box on player
 * builds, stderr on windowless) and returns non-zero; the caller should exit.
 * Returns 0 when the data is present.  Call after STU_GRAF_Init() and before
 * the first asset load.
 */
int Preflight_Game_Data(void);

/**
 * Copies CONFIG.MOM from the game data to the user data folder on the first run.
 * Call after Preflight_Game_Data() succeeds
 * and before Init_Engine().
 */
void Seed_User_Files(void);

/**
 * Non-blocking data-compatibility check.  Hashes the installed .LBX files
 * against the compiled-in known-good manifest (STU's g_lbx_manifest) and, when
 * some don't match a supported v1.31 distribution, shows a one-time
 * informational warning and continues.  A silent no-op when the manifest is
 * empty (not yet authored) or every file matches.  Player builds only; call
 * after preflight/seeding.
 */
void Check_Data_Compat(void);

/**
 * Force-refresh the writable per-user files (CONFIG.MOM)
 * from the discovered originals, backing up any existing copies into a
 * timestamped backup-YYYYMMDD-HHMMSS/ subdir of the user data dir first.  Wired
 * to the --orig-files flag; use instead of Seed_User_Files().  Player only.
 */
void Reseed_User_Files(void);

#ifdef __cplusplus
}
#endif

#endif /* MAGIC_INIT_H */
