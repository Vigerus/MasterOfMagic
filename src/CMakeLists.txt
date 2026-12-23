set_source_files_properties(Magic.c ReMoM_Init.c Automation_Driver.c Settings_Ini.c PROPERTIES LANGUAGE CXX)
add_executable(Magic Magic.c ReMoM_Init.c Automation_Driver.c Settings_Ini.c ReMoM_Init.h Automation_Driver.h Settings_Ini.h ${PROJECT_SOURCE_DIR}/props/SDL3.props)

set_target_properties(Magic PROPERTIES POSITION_INDEPENDENT_CODE ON)

# Function names in Linux crash reports.
set_target_properties(Magic PROPERTIES ENABLE_EXPORTS ON)

target_link_libraries(Magic PUBLIC
    momlib
    MOX
    STU
    Platform
    SDL3::SDL3
)

target_include_directories(Magic PUBLIC
    ${PROJECT_SOURCE_DIR}
    ${PROJECT_SOURCE_DIR}/src
)

set_target_properties(Magic PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:Magic>"
)
