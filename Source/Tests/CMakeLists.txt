# All automatic tests. Run bin/<config>/Tests, or ctest.
magic_module(Tests EXECUTABLE USES Defs Core Platform Engine GameApi Game ${RULES_MODULES})

# Tests may see everything, also what a module keeps to itself. The old code starts up in Magic_Init.cpp.
target_include_directories(Tests PRIVATE "${CMAKE_SOURCE_DIR}/Source/Battle/Private" "${CMAKE_SOURCE_DIR}/Source/Game/Private" "${CMAKE_SOURCE_DIR}/Source/Magic/Private")
target_sources(Tests PRIVATE
    "${CMAKE_SOURCE_DIR}/Source/Magic/Private/Magic_Init.cpp"
    "${CMAKE_SOURCE_DIR}/Source/Magic/Private/Settings_Ini.cpp"
    "${CMAKE_SOURCE_DIR}/props/GoogleTest.props"
)

target_compile_definitions(Tests PRIVATE "TESTS_EXPECTED_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/Expected\"")
target_link_libraries(Tests PRIVATE Game Session Engine Core Platform SDL3::SDL3 gtest)

add_dependencies(Tests copy_config copy_sdl3)
set_target_properties(Tests PROPERTIES
    ENABLE_EXPORTS ON
    VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:Tests>"
)

# Every test in a process of its own, as the old code keeps its state in globals. Each has its own folder, so they can run at the same time.
set(MAGIC_TEST_TIMEOUT 120 CACHE STRING "Seconds for one test. More with AddressSanitizer")
include(GoogleTest)
gtest_discover_tests(Tests DISCOVERY_MODE PRE_TEST WORKING_DIRECTORY "$<TARGET_FILE_DIR:Tests>" PROPERTIES TIMEOUT ${MAGIC_TEST_TIMEOUT})
