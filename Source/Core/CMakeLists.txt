# Logging, crash reports, ini files, finding the game data.
# TODO: Core should not use Engine and Game.
magic_module(Core USES Defs Engine Game)

if(WIN32)
    target_link_libraries(Core PUBLIC dbghelp)
endif()
