
# Platform library — all platform-specific code lives here.
# Only the windowed Platform library links SDL directly.
# MoX and MoM include Platform.h but do NOT link any platform library;
# the executables link the appropriate platform implementation themselves.
#
# Two distinct libraries are always produced:
#   Platform_Windowless — no display, no audio, no external deps.  DeMoM and
#                       the test executables link this.
#   Platform          — the windowed backend, on SDL3.  ReMoM links this.

option(MOUSE_DEBUG "Enable verbose mouse input debug logging to stderr" OFF)



# =========================================================================
#  Platform_Windowless — always built, no external dependencies.
# =========================================================================

set(PLATFORM_WINDOWLESS_SOURCES
    windowless/windowless_PFL.c
    windowless/windowless_KD.c
    windowless/windowless_Timer.c
    windowless/windowless_EMM.c
    windowless/windowless_Audio.c
    windowless/windowless_State.c
    replay/Replay.c
    metrics/PFL_Perf.c
    viewport/PFL_Viewport.c        # Replay.c writes the scale mode into the replay header (fullscreen PLAN phase 5)
    viewport/PFL_Video_Settings.c
)
set_source_files_properties(${PLATFORM_WINDOWLESS_SOURCES} PROPERTIES LANGUAGE CXX)
add_library(Platform_Windowless STATIC ${PLATFORM_WINDOWLESS_SOURCES})

target_include_directories(Platform_Windowless PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_include_directories(Platform_Windowless PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/windowless
)

if(MOUSE_DEBUG)
    target_compile_definitions(Platform_Windowless PUBLIC MOUSE_DEBUG)
endif()



# =========================================================================
#  Platform — windowed backend (SDL3).
# =========================================================================

set(PLATFORM_SOURCES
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
    replay/Replay.c
)

# In-engine A/V capture for rendering the scripted demo video.  Platform_Video_Update()
# feeds it frames, sdl3_Audio.c the mixed audio.
list(APPEND PLATFORM_SOURCES capture/PFL_Capture.c)

# Platform-Input Layer 1: input responsiveness/smoothness metrics (runtime-gated, off by default).
# Backend-agnostic; the windowed backend feeds it ticks, cursor polls, and present timing.
list(APPEND PLATFORM_SOURCES metrics/PFL_Input_Metrics.c)

# Performance layer: the PERF_ZONE/PERF_CALL zone recorder and percentile reporter.  Also built
# into Platform_Windowless above, because the windowless DeMoM runner is where logic timing (Mode A)
# is measured.  The zone macros are compiled out unless the PERF_INSTRUMENT build option is ON;
# this file is always compiled so the runtime gate and reporter link either way.
list(APPEND PLATFORM_SOURCES metrics/PFL_Perf.c)

# Viewport: where the game image goes in the window, and the window <-> game mouse mapping (fullscreen PLAN phase 1).
# Pure C, backend-agnostic; unit-tested in platform/tests.
list(APPEND PLATFORM_SOURCES viewport/PFL_Viewport.c)
# [Video] settings from ReMoM.ini (fullscreen PLAN phase 3), shared by every windowed backend.
list(APPEND PLATFORM_SOURCES viewport/PFL_Video_Settings.c)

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

add_subdirectory(tests)
