
# =========================================================================
#  demo_vga — stand-alone VGA / video-effect demo harness.
#
#  A separate executable that links the engine libraries and drives real MoX
#  video effects (PageFlip_Dissolve, VGA_PartCopyFromF3, ...) through the
#  platform layer.  It does not modify or depend on any game entry point
#  (ReMoM.c / MOM_main).  Add effects by dropping in effect_<name>.c and
#  registering them in demo_main.c (see demo_effects.h).
#
#  Usage:  demo_vga <effect>     (run with no args to list effects)
# =========================================================================

add_executable(demo_vga
    demo_main.c
    demo_harness.c
    demo_crash.c
    effect_dissolve.c
    effect_earthquake.c
    effect_screen.c
    effect_summon.c
    effect_lose.c
    effect_win.c
    effect_collage.c
    effect_score.c
    effect_mastery.c
    effect_vanish.c
    effect_somlose.c
    effect_somwin.c
    effect_conquest.c
    effect_expand.c
    effect_scast.c
    ${PROJECT_SOURCE_DIR}/src/ReMoM_Init.c   # full engine boot for the `score` / `mastery` effects
)
get_target_property(DEMO_SOURCES demo_vga SOURCES)
set_source_files_properties(${DEMO_SOURCES} PROPERTIES LANGUAGE CXX)

set_target_properties(demo_vga PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_link_libraries(demo_vga PUBLIC
    momlib
    MOX
    STU
    Platform
    SDL3::SDL3
)

target_include_directories(demo_vga PUBLIC
    ${PROJECT_SOURCE_DIR}
)

add_dependencies(demo_vga copy_sdl3)

set_target_properties(demo_vga PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:demo_vga>"
)
