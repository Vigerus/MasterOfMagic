# Window, input, timing, video and audio on SDL3.
option(MOUSE_DEBUG "Enable verbose mouse input debug logging to stderr" OFF)

magic_module(Platform USES Core)

if(MOUSE_DEBUG)
    target_compile_definitions(Platform PUBLIC MOUSE_DEBUG)
endif()

target_link_libraries(Platform PRIVATE SDL3::SDL3)
if(WIN32)
    target_link_libraries(Platform PRIVATE winmm)  # MIDI out (sdl3_Music.cpp)
endif()
