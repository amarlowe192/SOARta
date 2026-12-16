cmake_minimum_required(VERSION 3.16)
project(SOARta LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# The demo window (soarta_gui) draws with raylib, a small C graphics library.
# CMake downloads a pinned release the first time it configures, so nothing
# has to be installed. raylib is used for drawing only: every data structure
# and all scheduling stay in SOARta's own code. Turn this off with
# -DSOARTA_BUILD_GUI=OFF to build just the program and the tests.
option(SOARTA_BUILD_GUI "Build the soarta_gui demo window (downloads raylib)" ON)
if(SOARTA_BUILD_GUI)
    include(FetchContent)
    set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
    set(CUSTOMIZE_BUILD OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(raylib
        URL https://github.com/raysan5/raylib/archive/refs/tags/6.2.tar.gz
        URL_HASH SHA256=df7a13129b1bec9e73a6962efff170beba310ee6eab8f94cd000b7316b4db5ee)
    # Declared before add_compile_options below, so raylib keeps its own flags.
    FetchContent_MakeAvailable(raylib)
    # raylib is third-party code: silence its warnings and treat its headers
    # as system headers, so our warning level applies to our code only.
    foreach(dep raylib glfw)
        if(TARGET ${dep})
            if(MSVC)
                target_compile_options(${dep} PRIVATE /w)
            else()
                target_compile_options(${dep} PRIVATE -w)
            endif()
        endif()
    endforeach()
    get_target_property(RAYLIB_INCLUDES raylib INTERFACE_INCLUDE_DIRECTORIES)
    set_target_properties(raylib PROPERTIES INTERFACE_SYSTEM_INCLUDE_DIRECTORIES "${RAYLIB_INCLUDES}")
endif()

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

if(SOARTA_BUILD_GUI)
    add_executable(soarta_gui
        gui/main.cpp
        gui/Theme.cpp
        ${SOARTA_CORE})
    target_include_directories(soarta_gui PRIVATE include gui)
    target_link_libraries(soarta_gui PRIVATE raylib)
    # Lets the window find scenarios/ even when CLion runs it from cmake-build-debug.
    target_compile_definitions(soarta_gui PRIVATE
        SOARTA_SCENARIO_DIR="${CMAKE_CURRENT_SOURCE_DIR}/scenarios")
endif()

enable_testing()
add_test(NAME soarta_tests COMMAND soarta_tests)
