
set(LIBSTU_SOURCES
    AI_METRICS.cpp
    STU_BRAK.cpp
    STU_CI.cpp
    STU_DBG.cpp
    STU_CLOG.cpp
    STU_DBG_MoM.cpp
    STU_DRAW.cpp
    STU_EMS.cpp
    STU_FIO.cpp
    STU_FMT.cpp
    STU_FON.cpp
    STU_GARB.cpp
    STU_GD.cpp
    STU_GD_MoM.cpp
    STU_GRAF.cpp
    STU_HASH.cpp
    STU_INI.cpp
    STU_INIT.cpp
    STU_INT.cpp
    STU_JSON.cpp
    STU_LOG.cpp
    STU_MSG.cpp
    STU_PRN.cpp
    STU_SND.cpp
    STU_TST.cpp
    STU_UTIL.cpp
    STU_VLD.cpp
    STU_WAV.cpp
    STU_WRLD.cpp
    STU_XTRC.cpp
    lbx_manifest.cpp
    ${PROJECT_SOURCE_DIR}/ext/stu_compat.cpp
)

add_library(STU STATIC ${LIBSTU_SOURCES})

# STU_BRAK.cpp symbolizes crash stacks via DbgHelp on Windows.  PUBLIC so every consumer of STU
# (ReMoM, DeMoM, tests, tools) links it too -- a static lib cannot carry it for them.
# The MSVC build also gets it from STU_BRAK.cpp's #pragma comment(lib), but clang/MinGW do not
# honour that pragma, so state it here as well.
if(WIN32)
    target_link_libraries(STU PUBLIC dbghelp)
endif()

target_include_directories(STU PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)
