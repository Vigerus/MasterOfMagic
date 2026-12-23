
set(LIBMOX_SOURCES
    AIL.c
    Allocate.c
    Allocate_Pool.c
    angle.c
    capture.c
    CFG.c
    DOS.c
    EMS/EMS.c
    EXIT.c
    Fields.c
    file_ani.c
    Fonts.c
    Init_Data/FONTS_LBX.c
    GENDRAW.c
    GFILE.c
    Graphics.c
    FLIC_Draw.c
    Help.c
    Input.c
    IO_Buffer.c
    Keyboard.c
    LBX_Load.c
    LOADSAVE.c
    Mouse.c
    MOM_DAT.c
    MOX_DAT.c
    MOX_SET.c
    MOX_SND.c
    MOX_T4.c
    MOX2.c
    paragrph.c
    random.c
    SOUND.c
    special.c
    TEXTBOX.c
    Timer.c
    Util.c
    Video.c
    Video2.c
)

set_source_files_properties(${LIBMOX_SOURCES} PROPERTIES LANGUAGE CXX)
# generated data; its designated initializers need C++20
set_source_files_properties(Init_Data/FONTS_LBX.c PROPERTIES LANGUAGE C)
file(GLOB_RECURSE LIBMOX_HEADERS CONFIGURE_DEPENDS *.h)
add_library(MOX STATIC ${LIBMOX_SOURCES} ${LIBMOX_HEADERS})

target_include_directories(MOX PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

# MoX needs the platform/include path for Platform.h / Platform_Keys.h /
# Platform_Replay.h, but does NOT link any platform library.  The actual
# implementation library (Platform_Windowless or Platform) is linked by the
# executables (DeMoM, ReMoM, tests) — keeping MoX library-agnostic lets
# the same MoX object code be linked into both windowless and windowed builds.
target_include_directories(MOX PUBLIC
    ${PROJECT_SOURCE_DIR}/platform/include
)
