# Each module is a folder with
#   Public   headers that other modules can include
#   Private  .cpp files and the headers only this module uses
# Files are found by themselves, there is no list to update. Include a header by its name: #include "WorldDefs.h"

# magic_module(<name> USES <modules>)
#   Compiles the module and lets it include the Public headers of the modules it uses.
function(magic_module name)
    cmake_parse_arguments(ARG "EXECUTABLE" "" "USES" ${ARGN})

    file(GLOB_RECURSE sources CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/Private/*.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Private/*.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/Public/*.h"
    )
    source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" FILES ${sources})

    if(ARG_EXECUTABLE)
        add_executable(${name} ${sources})
    else()
        add_library(${name} STATIC ${sources})
    endif()

    target_include_directories(${name} PRIVATE Public Private)
    foreach(module IN LISTS ARG_USES)
        target_include_directories(${name} PRIVATE "${CMAKE_SOURCE_DIR}/Source/${module}/Public")
    endforeach()
endfunction()

# The rules of the game. They see each other's Public headers, and nothing of Engine, Platform and Game.
# AI, GameUI and Network never get them in USES.
set(RULES_MODULES Wizards Units Towns Diplomacy Spells Battle World Pathfinding Session)
function(rules_module name)
    magic_module(${name} USES Defs Core GameApi ${RULES_MODULES})
endfunction()

add_subdirectory(Defs)
add_subdirectory(Core)
add_subdirectory(GameApi)
foreach(module IN LISTS RULES_MODULES)
    add_subdirectory(${module})
endforeach()
add_subdirectory(Platform)
add_subdirectory(Engine)
add_subdirectory(Game)
add_subdirectory(Magic)

if(MAGIC_TESTS)
    add_subdirectory(Tests)
endif()
