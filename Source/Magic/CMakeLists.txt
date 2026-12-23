# The program.
magic_module(Magic EXECUTABLE USES Defs Core Platform Engine Game)

target_sources(Magic PRIVATE "${CMAKE_SOURCE_DIR}/props/SDL3.props")

# Function names in Linux crash reports.
set_target_properties(Magic PROPERTIES ENABLE_EXPORTS ON)

target_link_libraries(Magic PRIVATE Game Engine Core Platform SDL3::SDL3)

set_target_properties(Magic PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:Magic>"
)
