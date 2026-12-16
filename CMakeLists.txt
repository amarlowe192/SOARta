cmake_minimum_required(VERSION 3.16)
project(SOARta LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -pedantic)
endif()

# Code shared by the program and the tests.
set(SOARTA_CORE
    src/Scenario.cpp
    src/GraphAlgorithms.cpp
    src/Dispatcher.cpp
    src/PlannedInterfaces.cpp)

add_executable(soarta main.cpp ${SOARTA_CORE})
target_include_directories(soarta PRIVATE include)

add_executable(soarta_tests
    tests/test_main.cpp
    tests/test_structures.cpp
    tests/test_end_to_end.cpp
    tests/test_workflow.cpp
    ${SOARTA_CORE})
target_include_directories(soarta_tests PRIVATE include tests)
# Lets the end-to-end tests find scenarios/ no matter where they are run from.
target_compile_definitions(soarta_tests PRIVATE
    SOARTA_SCENARIO_DIR="${CMAKE_CURRENT_SOURCE_DIR}/scenarios")

enable_testing()
add_test(NAME soarta_tests COMMAND soarta_tests)
