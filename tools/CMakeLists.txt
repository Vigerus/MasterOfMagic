
# =========================================================================
#  Standalone Tools
#
#  Small CLI utilities that don't depend on the game engine.  These can be
#  run against save files produced by any version of Master of Magic (OG,
#  ReMoM, DeMoM).
# =========================================================================


# --- savedump: dump a .GAM save file to structured text ---

add_executable(savedump
    savedump.c
    ${PROJECT_SOURCE_DIR}/src/Game_Save_Dump.c
)

target_include_directories(savedump PRIVATE
    ${PROJECT_SOURCE_DIR}
)

target_link_libraries(savedump PRIVATE STU)

set_target_properties(savedump PROPERTIES
    POSITION_INDEPENDENT_CODE ON
)


# --- rmr2hms: translate a .RMR replay recording to a .hms scenario script ---

add_executable(rmr2hms
    rmr2hms.c
)

set_target_properties(rmr2hms PROPERTIES
    POSITION_INDEPENDENT_CODE ON
)


# --- lbx_hashes: generate the compiled-in known-good LBX SHA-256 manifest ---
# Point it at a Master of Magic install dir + version tag; it prints C rows for
# STU/src/lbx_manifest.c.  See that file's header for the workflow.

add_executable(lbx_hashes
    lbx_hashes.c
)

target_link_libraries(lbx_hashes PRIVATE STU)

set_target_properties(lbx_hashes PROPERTIES
    POSITION_INDEPENDENT_CODE ON
)

# --- lbx_extract: extract LBX archive entries to standalone files ---
# Standalone container reader; no engine dependencies.  Strips the 16-byte
# 0xDEAF sound wrapper so MUSIC.LBX / SOUNDFX.LBX entries come out as plain
# .XMI / .VOC that external tools (wildmidi, etc.) accept.
#   lbx_extract --list assets/MUSIC.LBX
#   lbx_extract -o out assets/MUSIC.LBX 0     -> out/MUSIC_000.XMI

add_executable(lbx_extract
    lbx_extract.c
)

set_target_properties(lbx_extract PROPERTIES
    POSITION_INDEPENDENT_CODE ON
)


# --- gtl2op2: Miles/AIL Global Timbre Library -> DMX GENMIDI (.op2) FM bank ---
# Transcodes FAT.OPL / FAT.AD into a bank WildMIDI can load, so MoM's own
# timbres voice the music instead of generic General MIDI.
#   gtl2op2 assets/__FAT/FAT.OPL out/xmi/fatman.op2
#   wildmidi -c out/xmi/fatman.op2 -o track.wav out/xmi/MUSIC_100.XMI

add_executable(gtl2op2
    gtl2op2.c
)

set_target_properties(gtl2op2 PROPERTIES
    POSITION_INDEPENDENT_CODE ON
)


# --- Extract_FONTS_LBX: extract FONTS.LBX data into embeddable C source ---
# cd ~/STU/devel/ReMoM/ && cmake --build build --target Extract_FONTS_LBX
# cd ~/STU/devel/ReMoM/build/bin/Debug && ./Extract_FONTS_LBX
# The tool is now at build/bin/Debug/Extract_FONTS_LBX. To generate the real data, run it from the directory where FONTS.LBX lives and copy the output to MoX/src/Init_Data/FONTS_LBX.c.
# jbalcomb@iMustAi:~/STU/devel/ReMoM/assets$ ../build/bin/Debug/Extract_FONTS_LBX 
# >>> Extract_FONTS_LBX: wrote FONTS_LBX.c
# jbalcomb@iMustAi:~/STU/devel/ReMoM/assets$ mv FONTS_LBX.c ../MoX/src/Init_Data/
add_executable(Extract_FONTS_LBX Extract_FONTS_LBX.c)

target_include_directories(Extract_FONTS_LBX PRIVATE
    ${PROJECT_SOURCE_DIR}
    ${PROJECT_SOURCE_DIR}/src
)

target_link_libraries(Extract_FONTS_LBX PRIVATE
    STU
    MOX
    momlib
    Platform_Windowless
)

set_target_properties(Extract_FONTS_LBX PROPERTIES POSITION_INDEPENDENT_CODE ON)


# --- lbx_image_export: export LBX picture (FLIC) entries to PNG via the engine's own Draw() ---
# Links the engine on purpose: the export is the game's decode by construction, so there is one
# authoritative FLIC reader.  Phase 1a of doc/@AI_Plans/PLAN-Graphics-Upscale.md.
#   lbx_image_export -d assets -o out LOAD 0   -> out/LOAD_000_indexed.png, out/LOAD_000_rgba.png
add_executable(lbx_image_export lbx_image_export.c)

target_include_directories(lbx_image_export PRIVATE
    ${PROJECT_SOURCE_DIR}
    ${PROJECT_SOURCE_DIR}/src
)

target_link_libraries(lbx_image_export PRIVATE
    STU
    MOX
    momlib
    Platform_Windowless
)

set_target_properties(lbx_image_export PROPERTIES POSITION_INDEPENDENT_CODE ON)


# --- row check: does SDL3's nearest-neighbour scaling draw each row/column where the Viewport's mouse mapping counts it? ---
#  PLAN-Aspect-Ratio.md phase 13. Dev/QA tool: not installed.
add_executable(remom_row_check_sdl3 remom_row_check_sdl3.c)
target_link_libraries(remom_row_check_sdl3 PRIVATE SDL3::SDL3)
add_dependencies(remom_row_check_sdl3 copy_sdl3)
