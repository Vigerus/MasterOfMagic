/*
    WIZARDS.EXE
    seg050
    
    MoO2: Module: LOADSAVE
*/

// #ifdef STU_DEBUG
#include "STU_DBG.h"
#include "STU_TST.h"
// #endif

#include "STU_LOG.h"
#include "STU_GRAF.h"  /* STU_GRAF_Open_User / _User_LOF -- writable saves + MAGIC.SET */

#include "stu_compat.h"

#include "DosFile.h"
#include "MOM_DAT.h"
#include "MOX_DAT.h"  /* _players[]; _screen_seg; */
#include "MOX_SET.h"  /* magic_set */
#include "Util.h"

#include "Platform.h"

#include <assert.h>     /* assert() */
#include <math.h>       /* sqrt() */
#include <stddef.h>     /* NULL */
#include <stdio.h>      /* FILE; fclose(), fread(), fseek(); */
#include <stdlib.h>
#include <string.h>     /* memset(), stu_strcat(), stu_strcpy(); */
#include "LOADSAVE.h"



uint8_t _save_gam[LEN_SAVE_GAM_FILE];

/* CLAUDE: test-support -- when non-NULL, Load_SAVE_GAM() opens this file instead of deriving the name from the slot index. One-shot: cleared on use so normal slot loads are unaffected afterwards. Set by DeMoM's --combat mode to load named fixture saves (e.g. SAVECMBT.GAM). */
const char * g_load_save_gam_name_override = NULL;



/*
    Magic's own data follows the original save data:
        char id[4], int16_t version, int16_t city count, then for each city: int16_t queue size, int16_t products[queue size]
    A save without it is an original or a ReMoM one, and is not loaded.
    Behind that Save_People() adds what the people know, found from the end of the file. A save without it is loaded.
*/
#define SAVE_GAM_VERSION 1

static const char save_gam_id[4] = { 'M', 'A', 'G', 'C' };

static void Write_SAVE_GAM_Extension(FILE * file_pointer)
{
    int16_t version = SAVE_GAM_VERSION;
    int16_t itr = 0;

    stu_fwrite(save_gam_id, 1, sizeof(save_gam_id), file_pointer);
    stu_fwrite(&version, sizeof(version), 1, file_pointer);
    stu_fwrite(&_cities, sizeof(_cities), 1, file_pointer);

    for(itr = 0; itr < _cities; itr++)
    {
        stu_fwrite(&_city_queues[itr].count, sizeof(int16_t), 1, file_pointer);
        stu_fwrite(_city_queues[itr].products, sizeof(int16_t), _city_queues[itr].count, file_pointer);
    }
}

/* returns 0 if there is none */
static int16_t Read_SAVE_GAM_Version(FILE * file_pointer)
{
    char id[4] = { 0, 0, 0, 0 };
    int16_t version = 0;

    if(
        (stu_fread(id, 1, sizeof(id), file_pointer) != sizeof(id))
        ||
        (memcmp(id, save_gam_id, sizeof(id)) != 0)
        ||
        (stu_fread(&version, sizeof(version), 1, file_pointer) != 1)
    )
    {
        return 0;
    }

    return version;
}

static int16_t Read_City_Queues(FILE * file_pointer)
{
    int16_t city_count = 0;
    int16_t itr = 0;

    if((stu_fread(&city_count, sizeof(city_count), 1, file_pointer) != 1) || (city_count != _cities))
    {
        return ST_FALSE;
    }

    for(itr = 0; itr < city_count; itr++)
    {
        if(
            (stu_fread(&_city_queues[itr].count, sizeof(int16_t), 1, file_pointer) != 1)
            ||
            (_city_queues[itr].count < 0)
            ||
            (_city_queues[itr].count > CITY_QUEUE_SIZE)
            ||
            (stu_fread(_city_queues[itr].products, sizeof(int16_t), _city_queues[itr].count, file_pointer) != (size_t)_city_queues[itr].count)
        )
        {
            return ST_FALSE;
        }
    }

    return ST_TRUE;
}

/* Cities left without a queue get one from what they produce, see ITowns::SynchronizeQueue(). */
static void Read_SAVE_GAM_Extension(FILE * file_pointer)
{
    int16_t version = 0;

    memset(_city_queues, 0, sizeof(_city_queues));

    version = Read_SAVE_GAM_Version(file_pointer);

    if(version == 0)
    {
        return;
    }

    if((version > SAVE_GAM_VERSION) || (Read_City_Queues(file_pointer) == ST_FALSE))
    {
        LOG_ERROR(LOG_CAT_LOADSAVE, "Load_SAVE_GAM() can't read the city queues (save version %d)", version);
        memset(_city_queues, 0, sizeof(_city_queues));
    }
}

int16_t SAVE_GAM_Is_Supported(int16_t save_gam_idx)
{
    char file_name[LEN_FILE_NAME] = { 0 };
    const char * name = file_name;
    FILE * file_pointer = NULL;
    int16_t version = 0;

    snprintf(file_name, sizeof(file_name), "SAVE%d.GAM", (save_gam_idx + 1));

    if(g_load_save_gam_name_override != NULL)
    {
        name = g_load_save_gam_name_override;
    }

    file_pointer = STU_GRAF_Open_User(name, "rb");
    if(file_pointer == NULL)
    {
        return ST_TRUE;
    }

    if(fseek(file_pointer, LEN_SAVE_GAM_FILE, SEEK_SET) == 0)
    {
        version = Read_SAVE_GAM_Version(file_pointer);
    }

    stu_fclose(file_pointer);

    return (version == SAVE_GAM_VERSION);
}


// WZD o50p01
void Save_SAVE_GAM(int16_t save_gam_idx)
{
    char file_name[LEN_FILE_NAME] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    char temp_string[LEN_TEMP_STRING] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    FILE * file_pointer = NULL;
    long file_pointer_position = 0;

    TRACE_ENTER();

    if(save_gam_idx == ST_UNDEFINED)
    {
        stu_strcpy(file_name, "SAVETEST.GAM");
    }
    else
    {
        stu_itoa((save_gam_idx + 1), temp_string, 10);
        stu_strcpy(file_name, "SAVE");
        stu_strcat(file_name, temp_string);
        stu_strcat(file_name,".GAM");
    }

    file_pointer = STU_GRAF_Open_User(file_name, "wb");  /* CLAUDE: save -> user-data (WINDOWLESS: CWD) */
    assert(file_pointer != NULL);
    /* CLAUDE */  /* no asm counterpart: the OG (gfopen: int 21h / mov [_gf_fhandle], ax, no carry test) writes to the DOS error code used as a handle; ReMoM would pass NULL to the writes */
    if(file_pointer == NULL)
    {
        LOG_ERROR(LOG_CAT_LOADSAVE, "Save_SAVE_GAM() failed to open \"%s\" for writing; the game was not saved", file_name);
        return;
    }

    file_pointer_position = stu_ftell(file_pointer);
    assert(file_pointer_position == 0);

    stu_fwrite(_HEROES2[0], sizeof(struct s_HERO), NUM_HERO_TYPES, file_pointer);
    stu_fwrite(_HEROES2[1], sizeof(struct s_HERO), NUM_HERO_TYPES, file_pointer);
    stu_fwrite(_HEROES2[2], sizeof(struct s_HERO), NUM_HERO_TYPES, file_pointer);
    stu_fwrite(_HEROES2[3], sizeof(struct s_HERO), NUM_HERO_TYPES, file_pointer);
    stu_fwrite(_HEROES2[4], sizeof(struct s_HERO), NUM_HERO_TYPES, file_pointer);
    stu_fwrite(_HEROES2[5], sizeof(struct s_HERO), NUM_HERO_TYPES, file_pointer);

    file_pointer_position = stu_ftell(file_pointer);
    assert(file_pointer_position == 2520);

    stu_fwrite(&_num_players, 1, 2, file_pointer);
    stu_fwrite(&_landsize , 1, 2, file_pointer);
    stu_fwrite(&_magic, 1, 2, file_pointer);
    stu_fwrite(&_difficulty, 1, 2, file_pointer);
    stu_fwrite(&_cities, 1, 2, file_pointer);
    stu_fwrite(&_units, 1, 2, file_pointer);
    stu_fwrite(&_turn, 1, 2, file_pointer);
    stu_fwrite(&_unit, 1, 2, file_pointer);

    file_pointer_position = stu_ftell(file_pointer);
    assert(file_pointer_position == 2536);

    stu_fwrite(_players, NUM_PLAYERS, 1224, file_pointer);
    // stu_fwrite(_players, PLAYER_COUNT_MAX, sizeof(struct s_WIZARD), file_pointer);

    file_pointer_position = stu_ftell(file_pointer);
    assert(file_pointer_position == 9880);  /* 2536 + (6 * 1224) = 2536 + 7344 = 9880 */

    stu_fwrite(_world_maps, NUM_PLANES, 4800, file_pointer);

    file_pointer_position = stu_ftell(file_pointer);
    assert(file_pointer_position == 19480);

    stu_fwrite(connectivity_grid_land, NUM_PLANES, 96, file_pointer);
    stu_fwrite(connectivity_grid_sea, NUM_PLANES, 96, file_pointer);

    file_pointer_position = stu_ftell(file_pointer);
    assert(file_pointer_position == 19864);

    stu_fwrite(_landmasses, NUM_PLANES, 2400, file_pointer);

    file_pointer_position = stu_ftell(file_pointer);
    assert(file_pointer_position == 24664);

    stu_fwrite(_NODES, NUM_NODES, 48, file_pointer);

    file_pointer_position = stu_ftell(file_pointer);
    assert(file_pointer_position == 26104);

    stu_fwrite(_FORTRESSES, NUM_FORTRESSES, 4, file_pointer);
    // stu_fwrite(_FORTRESSES, FORTRESS_COUNT_MAX, sizeof(struct s_FORTRESS), file_pointer);

    file_pointer_position = stu_ftell(file_pointer);
    assert(file_pointer_position == 26128);

    stu_fwrite(_TOWERS, NUM_TOWERS, 4, file_pointer);
    // stu_fwrite(_TOWERS, TOWER_COUNT_MAX, sizeof(struct s_TOWER), file_pointer);

    file_pointer_position = stu_ftell(file_pointer);
    assert(file_pointer_position == 26152);

    stu_fwrite(_LAIRS, NUM_LAIRS, 24, file_pointer);

    file_pointer_position = stu_ftell(file_pointer);
    assert(file_pointer_position == 28600);

    stu_fwrite(_ITEMS, NUM_ITEMS, 50, file_pointer);

    file_pointer_position = stu_ftell(file_pointer);
    assert(file_pointer_position == 35500);

    stu_fwrite(_CITIES, NUM_CITIES, 114, file_pointer);
    // stu_fwrite(_CITIES, CITY_COUNT_MAX, sizeof(struct s_CITY), file_pointer);

    file_pointer_position = stu_ftell(file_pointer);
    assert(file_pointer_position == 46900);

    stu_fwrite(_UNITS, NUM_UNITS, 32, file_pointer);
    // stu_fwrite(_UNITS, UNIT_COUNT_MAX, sizeof(struct s_UNIT), file_pointer);

    file_pointer_position = stu_ftell(file_pointer);
    assert(file_pointer_position == 79188);

    stu_fwrite(_map_square_terrain_specials, NUM_PLANES, 2400, file_pointer);

    file_pointer_position = stu_ftell(file_pointer);
    assert(file_pointer_position == 83988);

    stu_fwrite(_square_explored, NUM_PLANES, 2400, file_pointer);

    file_pointer_position = stu_ftell(file_pointer);
    assert(file_pointer_position == 88788);

    // TODO  sizeof(struct s_MOVE_MODE_COST_MAPS)
    stu_fwrite(movement_mode_cost_maps, NUM_PLANES, 14400, file_pointer);

    file_pointer_position = stu_ftell(file_pointer);
    assert(file_pointer_position == 117588);

    stu_fwrite(events_table, 1, 100, file_pointer);

    file_pointer_position = stu_ftell(file_pointer);
    assert(file_pointer_position == 117688);

    stu_fwrite(_map_square_flags, NUM_PLANES, 2400, file_pointer);

    file_pointer_position = stu_ftell(file_pointer);
    assert(file_pointer_position == 122488);

    stu_fwrite(&grand_vizier, 1, 2, file_pointer);

    file_pointer_position = stu_ftell(file_pointer);
    assert(file_pointer_position == 122490);

    stu_fwrite(_prefab_item_table, 250, 1, file_pointer);

    file_pointer_position = stu_ftell(file_pointer);
    assert(file_pointer_position == 122740);

    stu_fwrite(hero_names_table, sizeof(struct s_INACTV_HERO), NUM_HERO_TYPES, file_pointer);

    file_pointer_position = stu_ftell(file_pointer);
    assert(file_pointer_position == LEN_SAVE_GAM_FILE);

    Write_SAVE_GAM_Extension(file_pointer);

    fclose(file_pointer);

    if(save_gam_idx != ST_UNDEFINED)  /* HACK */
    {
        // � don't save settings for continue/auto-save ?
        if(save_gam_idx < 8)
        {
            magic_set.Have_Save[save_gam_idx] = ST_TRUE;
            file_pointer = STU_GRAF_Open_User("MAGIC.SET", "wb");  /* CLAUDE: -> user-data */
            /* CLAUDE */  /* no asm counterpart: the OG (gfopen: int 21h / mov [_gf_fhandle], ax, no carry test) writes to the DOS error code used as a handle; ReMoM would pass NULL to the writes */
            if(file_pointer == NULL)
            {
                LOG_ERROR(LOG_CAT_LOADSAVE, "Save_SAVE_GAM() failed to open \"MAGIC.SET\" for writing; the settings were not saved");
            }
            else
            {
            stu_fwrite(&magic_set, sizeof(struct s_MAGIC_SET), 1, file_pointer);
            fclose(file_pointer);
            }
        }
    }

    TRACE_EXIT();

}


// WZD o50p02
void Load_SAVE_GAM(int16_t save_gam_idx)
{
    char file_name[LEN_FILE_NAME] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    char temp_string[LEN_TEMP_STRING] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    FILE * file_pointer = NULL;
    int32_t file_size = 0;
    int16_t file_size_flag = 0;
    long file_pointer_position = 0;
    /* CLAUDE */ const char * load_file_name = file_name;  /* the name actually opened: file_name, or the named-save override, which can be longer than LEN_FILE_NAME */

    TRACE_ENTER();

    /* _unit trajectory: snapshot BEFORE Load_SAVE_GAM does anything,
     * so we can compare against OG-MoM trace where _unit's first
     * write is DOS reading the saved value via INT 21h.  Per
     * og_overlay_findings.md "Save-loaded values land in memory via
     * DOS" -- in ReMoM this happens via stu_fread below; we want to
     * see (a) _unit's value before, (b) immediately after the
     * _unit-specific fread, and (c) after the whole function. */
    LOG_INFO(LOG_CAT_LOADSAVE, "Load_SAVE_GAM _unit BEFORE = %d", _unit);

    /* CLAUDE: --load trace point 3 of 3 -- right before g_load_save_gam_name_override is USED.
       save_gam_idx is logged alongside it because the override replaces only the FILENAME: the index
       keeps whatever the caller passed (scr_Continue passes 8, DeMoM's named-save path passes
       ST_UNDEFINED), and anything downstream keying off the index still sees the caller's value. */
    LOG_INFO(LOG_CAT_LOADSAVE, "[--load] USE Load_SAVE_GAM: save_gam_idx=%d  g_load_save_gam_name_override=%p \"%s\"", save_gam_idx, (void *)g_load_save_gam_name_override, (g_load_save_gam_name_override != NULL) ? g_load_save_gam_name_override : "(null)");

    /* CLAUDE: test-support named-save override (see g_load_save_gam_name_override above). */
    if(g_load_save_gam_name_override != NULL)
    {
        // stu_strcpy(file_name, g_load_save_gam_name_override);
        /* CLAUDE */ load_file_name = g_load_save_gam_name_override;  /* point at it: copying a name or path of LEN_FILE_NAME (20) or more into file_name overran the stack buffer */
        g_load_save_gam_name_override = NULL;
    }
    else
    if(save_gam_idx == ST_UNDEFINED)
    {
        stu_strcpy(file_name, "SAVETEST.GAM");
    }
    else
    {
        stu_itoa((save_gam_idx + 1), temp_string, 10);
        stu_strcpy(file_name, "SAVE");
        stu_strcat(file_name, temp_string);
        stu_strcat(file_name,".GAM");
    }

    /* CLAUDE: the filename actually resolved, and the index it will be carried alongside. */
    LOG_INFO(LOG_CAT_LOADSAVE, "[--load] RESOLVED Load_SAVE_GAM: file_name=\"%s\"  save_gam_idx=%d  (override now %s)", load_file_name, save_gam_idx, (g_load_save_gam_name_override == NULL) ? "consumed/NULL" : "STILL SET");

    file_size = STU_GRAF_User_LOF(load_file_name);  /* CLAUDE: save -> user-data (WINDOWLESS: CWD) */
    // DONT  assert(file_size != 0);  crashes if there are no game-save files, like on first run
    
    // dx 1, ax 57764 === 65536 + 57764 = 123300
    if(file_size < LEN_SAVE_GAM_FILE)
    {
        file_size_flag = ST_TRUE;
    }


    // TODO  gfile_pointer = gfopen(file_name, "rb");
    file_pointer = STU_GRAF_Open_User(load_file_name, "rb");  /* CLAUDE: save -> user-data (WINDOWLESS: CWD) */
    if(file_pointer == NULL)
    {
        LOG_FATAL(LOG_CAT_LOADSAVE, "FATAL: Load_SAVE_GAM() failed to open file \"%s\"", load_file_name);
        stu_debugbreak();
    }

    file_pointer_position = stu_ftell(file_pointer);
    assert(file_pointer_position == 0);  // BoF

    stu_fread(_HEROES2_writable[0], sizeof(struct s_HERO), NUM_HERO_TYPES, file_pointer);
    stu_fread(_HEROES2_writable[1], sizeof(struct s_HERO), NUM_HERO_TYPES, file_pointer);
    stu_fread(_HEROES2_writable[2], sizeof(struct s_HERO), NUM_HERO_TYPES, file_pointer);
    stu_fread(_HEROES2_writable[3], sizeof(struct s_HERO), NUM_HERO_TYPES, file_pointer);
    stu_fread(_HEROES2_writable[4], sizeof(struct s_HERO), NUM_HERO_TYPES, file_pointer);
    stu_fread(_HEROES2_writable[5], sizeof(struct s_HERO), NUM_HERO_TYPES, file_pointer);

    file_pointer_position = stu_ftell(file_pointer);
    assert(file_pointer_position == 2520);

    stu_fread(&_num_players, 1, 2, file_pointer);
    stu_fread(&_landsize, 1, 2, file_pointer);
    stu_fread(&_magic, 1, 2, file_pointer);
    stu_fread(&_difficulty, 1, 2, file_pointer);
    stu_fread(&_cities_writable, 1, 2, file_pointer);
    stu_fread(&_units_writable, 1, 2, file_pointer);
    stu_fread(&_turn, 1, 2, file_pointer);
    stu_fread(&_unit, 1, 2, file_pointer);

    file_pointer_position = stu_ftell(file_pointer);
    assert(file_pointer_position == 2536);

    stu_fread(_players, NUM_PLAYERS, 1224, file_pointer);
    // stu_fread(_players, PLAYER_COUNT_MAX, sizeof(struct s_WIZARD), file_pointer);

    file_pointer_position = stu_ftell(file_pointer);
    assert(file_pointer_position == 9880);

    stu_fread(_world_maps, NUM_PLANES, 4800, file_pointer);

    file_pointer_position = stu_ftell(file_pointer);
    assert(file_pointer_position == 19480);

    stu_fread(connectivity_grid_land, NUM_PLANES, 96, file_pointer);
    stu_fread(connectivity_grid_sea, NUM_PLANES, 96, file_pointer);
    /* CLAUDE 2026-06-24: lifecycle trace; companion logs at ALLOC.c (allocate)
       and MAPGEN.c (after Build_Connectivity_Graphs).  See ALLOC.c for the why. */
    {
        char row[96 * 5];
        int plane, i, q;
        const unsigned char * tbls[2] = { (const unsigned char *)connectivity_grid_land, (const unsigned char *)connectivity_grid_sea };
        const char *         names[2] = { "connectivity_grid_land", "connectivity_grid_sea" };
        int t;
        LOG_INFO(LOG_CAT_LOADSAVE, "[connectivity_grids] event=load  (after stu_fread for both tables)");
        for (t = 0; t < 2; t++)
        {
            for (plane = 0; plane < NUM_PLANES; plane++)
            {
                q = 0;
                for (i = 0; i < 96; i++)
                {
                    q += snprintf(row + q, sizeof(row) - q, i ? ",%d" : "%d", (int)tbls[t][(plane * 96) + i]);
                }
                LOG_TRACE(LOG_CAT_LOADSAVE, "[connectivity_grids] event=load table=%s plane=%d bytes=%s", names[t], plane, row);
            }
        }
    }

    file_pointer_position = stu_ftell(file_pointer);
    assert(file_pointer_position == 19864);

    // 0x004d98	0x0960	2	Land mass IDs
    assert(file_pointer_position == 0x4D98);
    // stu_fread(_landmasses, NUM_PLANES, 2400, file_pointer);
    stu_fread(_landmasses, 2400, NUM_PLANES, file_pointer);

    file_pointer_position = stu_ftell(file_pointer);
    assert(file_pointer_position == 24664);

    stu_fread(_NODES, NUM_NODES, 48, file_pointer);

    file_pointer_position = stu_ftell(file_pointer);
    assert(file_pointer_position == 26104);

    /* past the types of _FORTRESSES, _CITIES and _city_queues: every caller goes on to TakeOverGame() */
    stu_fread(_FORTRESSES, NUM_FORTRESSES, 4, file_pointer);
    // stu_fread(_FORTRESSES, FORTRESS_COUNT_MAX, sizeof(struct s_FORTRESS), file_pointer);

    file_pointer_position = stu_ftell(file_pointer);
    assert(file_pointer_position == 26128);

    stu_fread(_TOWERS, NUM_TOWERS, 4, file_pointer);
    // stu_fread(_TOWERS, TOWER_COUNT_MAX, sizeof(struct s_TOWER), file_pointer);

    file_pointer_position = stu_ftell(file_pointer);
    assert(file_pointer_position == 26152);

    // stu_fread(_LAIRS, NUM_LAIRS, 24, file_pointer);
    /* HACK */  stu_fread(_LAIRS_writable, NUM_LAIRS, 24, file_pointer);

    file_pointer_position = stu_ftell(file_pointer);
    assert(file_pointer_position == 28600);

    stu_fread(_ITEMS_writable, NUM_ITEMS, 50, file_pointer);

    file_pointer_position = stu_ftell(file_pointer);
    assert(file_pointer_position == 35500);

    stu_fread(_CITIES, NUM_CITIES, 114, file_pointer);
    // stu_fread(_CITIES, CITY_COUNT_MAX, sizeof(struct s_CITY), file_pointer);

    file_pointer_position = stu_ftell(file_pointer);
    assert(file_pointer_position == 46900);

    stu_fread(_UNITS, NUM_UNITS, 32, file_pointer);
    // stu_fread(_UNITS, UNIT_COUNT_MAX, sizeof(struct s_UNIT), file_pointer);

    file_pointer_position = stu_ftell(file_pointer);
    assert(file_pointer_position == 79188);

    stu_fread(_map_square_terrain_specials, NUM_PLANES, 2400, file_pointer);

    file_pointer_position = stu_ftell(file_pointer);
    assert(file_pointer_position == 83988);

    stu_fread(_square_explored, NUM_PLANES, 2400, file_pointer);

    file_pointer_position = stu_ftell(file_pointer);
    assert(file_pointer_position == 88788);
    
    // TODO  sizeof(struct s_MOVE_MODE_COST_MAPS)
    stu_fread(movement_mode_cost_maps, NUM_PLANES, 14400, file_pointer);

    file_pointer_position = stu_ftell(file_pointer);
    assert(file_pointer_position == 117588);

    stu_fread(events_table, 1, 100, file_pointer);

    file_pointer_position = stu_ftell(file_pointer);
    assert(file_pointer_position == 117688);

    stu_fread(_map_square_flags, NUM_PLANES, 2400, file_pointer);

    file_pointer_position = stu_ftell(file_pointer);
    assert(file_pointer_position == 122488);

    stu_fread(&grand_vizier, 1, 2, file_pointer);

    file_pointer_position = stu_ftell(file_pointer);
    assert(file_pointer_position == 122490);

    stu_fread(_prefab_item_table, 250, 1, file_pointer);

    file_pointer_position = stu_ftell(file_pointer);
    assert(file_pointer_position == 122740);

    if(file_size_flag == ST_FALSE)
    {
        stu_fread(hero_names_table, sizeof(struct s_INACTV_HERO), NUM_HERO_TYPES, file_pointer);
    }
    else
    {
        /* OGBUG  a short (old-format) save clears the hero-names block with 545 (0x221) bytes, but it is 560 (35 x 16): the last 15 bytes keep the previous game's data */
        Clear_Memory((int8_t *)hero_names_table, 545);
    }

    file_pointer_position = stu_ftell(file_pointer);
    // assert(file_pointer_position == LEN_SAVE_GAM_FILE);
    /* CLAUDE */  /* no asm counterpart; a short (old-format) save skips the 560-byte hero block and ends at 122740, so test the full length only for a full save */
    assert((file_size_flag != ST_FALSE) || (file_pointer_position == LEN_SAVE_GAM_FILE));

    Read_SAVE_GAM_Extension(file_pointer);

    stu_fclose(file_pointer);

    TRACE_EXIT();

}



void Read_SAVE_GAM(void)
{
    FILE * file_pointer = NULL;
    file_pointer = stu_fopen_ci("SAVETEST.GAM", "rb");
    stu_fread(&_save_gam, LEN_SAVE_GAM_FILE, 1, file_pointer);
    stu_fclose(file_pointer);
}

void Write_SAVE_GAM(void)
{
    FILE * file_pointer = NULL;
    file_pointer = stu_fopen_ci("SAVETEST.GAM", "wb");
    stu_fwrite(&_save_gam, LEN_SAVE_GAM_FILE, 1, file_pointer);
    stu_fclose(file_pointer);
}
