
set(LIBMOX_SOURCES
    AIL.cpp
    Allocate.cpp
    Allocate_Pool.cpp
    angle.cpp
    capture.cpp
    CFG.cpp
    DOS.cpp
    EMS/EMS.cpp
    EXIT.cpp
    Fields.cpp
    file_ani.cpp
    Fonts.cpp
    Init_Data/FONTS_LBX.cpp
    GENDRAW.cpp
    GFILE.cpp
    Graphics.cpp
    FLIC_Draw.cpp
    Help.cpp
    Input.cpp
    IO_Buffer.cpp
    Keyboard.cpp
    LBX_Load.cpp
    LOADSAVE.cpp
    Mouse.cpp
    MOM_DAT.cpp
    MOX_DAT.cpp
    MOX_SET.cpp
    MOX_SND.cpp
    MOX_T4.cpp
    MOX2.cpp
    paragrph.cpp
    random.cpp
    SOUND.cpp
    special.cpp
    TEXTBOX.cpp
    Timer.cpp
    Util.cpp
    Video.cpp
    Video2.cpp
)

# generated data; its designated initializers need C++20
set_source_files_properties(Init_Data/FONTS_LBX.cpp PROPERTIES COMPILE_OPTIONS "$<IF:$<CXX_COMPILER_ID:MSVC>,/std:c++20,-std=c++20>")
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
