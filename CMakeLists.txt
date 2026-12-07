cmake_minimum_required(VERSION 3.16)
project(LMSPlanner VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(LMS_BUILD_GUI "Build the Qt GUI" ON)
option(LMS_BUILD_TESTS "Build the console tests" ON)

# ---------------------------------------------------------------------------
# Core: data structures and project logic. Plain C++, no STL or Qt containers.
# Header-only for now; .cpp files are added here as the project grows.
# ---------------------------------------------------------------------------
add_library(lms_core INTERFACE)
target_include_directories(lms_core INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/src)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    set(LMS_WARNINGS -Wall -Wextra -Wpedantic)
endif()

# ---------------------------------------------------------------------------
# Tests: a console program that checks every data structure.
# ---------------------------------------------------------------------------
if(LMS_BUILD_TESTS)
    enable_testing()
    add_executable(lms_tests
        tests/TestUtil.h
        tests/test_main.cpp
        tests/test_linear_structures.cpp
        tests/test_lookup_structures.cpp
        tests/test_graph.cpp
    )
    target_link_libraries(lms_tests PRIVATE lms_core)
    target_compile_options(lms_tests PRIVATE ${LMS_WARNINGS})
    add_test(NAME lms_tests COMMAND lms_tests)
endif()

# ---------------------------------------------------------------------------
# GUI: Qt only draws the windows; all logic stays in lms_core.
# ---------------------------------------------------------------------------
if(LMS_BUILD_GUI)
    find_package(Qt6 REQUIRED COMPONENTS Widgets)
    qt_standard_project_setup()

    qt_add_executable(LMSPlanner WIN32
        src/main.cpp
        src/gui/MainWindow.h
        src/gui/MainWindow.cpp
    )
    target_link_libraries(LMSPlanner PRIVATE lms_core Qt6::Widgets)
    target_compile_options(LMSPlanner PRIVATE ${LMS_WARNINGS})
endif()
