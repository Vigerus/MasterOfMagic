# Window, input, timing, video and audio on SDL3.
# MoX and MoM include Platform.h but do not link this library; the executable does.

option(MOUSE_DEBUG "Enable verbose mouse input debug logging to stderr" OFF)

set(PLATFORM_SOURCES
    capture/PFL_Capture.cpp
    metrics/PFL_Input_Metrics.cpp
    metrics/PFL_Perf.cpp
    replay/Replay.cpp
    sdl3/sdl3_Audio.cpp
    sdl3/sdl3_EMM.cpp
    sdl3/sdl3_Init.cpp
    sdl3/sdl3_KD.cpp
    sdl3/sdl3_MD.cpp
    sdl3/sdl3_Music.cpp
    sdl3/sdl3_PFL.cpp
    sdl3/sdl3_State.cpp
    sdl3/sdl3_Timer.cpp
    sdl3/sdl3_Video.cpp
    viewport/PFL_Video_Settings.cpp
    viewport/PFL_Viewport.cpp
)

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
    target_link_libraries(Platform PRIVATE winmm)  # MIDI out (sdl3_Music.cpp)
endif()
