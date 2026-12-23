# Window, input, timing, video and audio on SDL3.
# MoX and MoM include Platform.h but do not link this library; the executable does.

option(MOUSE_DEBUG "Enable verbose mouse input debug logging to stderr" OFF)

set(PLATFORM_SOURCES
    capture/PFL_Capture.c
    metrics/PFL_Input_Metrics.c
    metrics/PFL_Perf.c
    replay/Replay.c
    sdl3/sdl3_Audio.c
    sdl3/sdl3_EMM.c
    sdl3/sdl3_Init.c
    sdl3/sdl3_KD.c
    sdl3/sdl3_MD.c
    sdl3/sdl3_Music.c
    sdl3/sdl3_PFL.c
    sdl3/sdl3_State.c
    sdl3/sdl3_Timer.c
    sdl3/sdl3_Video.c
    viewport/PFL_Video_Settings.c
    viewport/PFL_Viewport.c
)

set_source_files_properties(${PLATFORM_SOURCES} PROPERTIES LANGUAGE CXX)
add_library(Platform STATIC ${PLATFORM_SOURCES})

if(MOUSE_DEBUG)
    target_compile_definitions(Platform PUBLIC MOUSE_DEBUG)
endif()

target_include_directories(Platform PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_include_directories(Platform PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/sdl3
)

target_link_libraries(Platform PRIVATE SDL3::SDL3)
if(WIN32)
    target_link_libraries(Platform PRIVATE winmm)  # MIDI out (sdl3_Music.c)
endif()
