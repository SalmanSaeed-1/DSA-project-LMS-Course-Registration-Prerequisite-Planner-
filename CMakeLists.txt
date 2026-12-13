cmake_minimum_required(VERSION 3.16)
project(LMSPlanner VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(LMS_BUILD_GUI "Build the Qt GUI" ON)
option(LMS_BUILD_TESTS "Build the console tests" ON)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    set(LMS_WARNINGS -Wall -Wextra -Wpedantic)
endif()

# ---------------------------------------------------------------------------
# Core: data structures and project logic. Plain C++, no STL or Qt containers.
# ---------------------------------------------------------------------------
add_library(lms_core STATIC
    src/ds/ArrayStack.h
    src/ds/BST.h
    src/ds/CircularQueue.h
    src/ds/DoublyLinkedList.h
    src/ds/Graph.h
    src/ds/HashMap.h
    src/ds/LinkedQueue.h
    src/ds/LinkedStack.h
    src/ds/SinglyLinkedList.h
    src/ds/Sorting.h
    src/core/Course.h
    src/core/DataStore.h
    src/core/DataStore.cpp
    src/core/Grades.h
    src/core/Grades.cpp
    src/core/Password.h
    src/core/Password.cpp
    src/core/Planner.h
    src/core/Planner.cpp
    src/core/Registration.h
    src/core/Registration.cpp
    src/core/Reports.h
    src/core/Reports.cpp
    src/core/Student.h
    src/core/Student.cpp
    src/core/TextUtil.h
    src/core/TextUtil.cpp
    src/core/University.h
    src/core/University.cpp
    src/core/User.h
)
target_include_directories(lms_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_options(lms_core PRIVATE ${LMS_WARNINGS})

# ---------------------------------------------------------------------------
# Tests: a console program that checks the data structures and core logic.
# ---------------------------------------------------------------------------
if(LMS_BUILD_TESTS)
    enable_testing()
    add_executable(lms_tests
        tests/TestUtil.h
        tests/test_main.cpp
        tests/test_linear_structures.cpp
        tests/test_lookup_structures.cpp
        tests/test_graph.cpp
        tests/test_core.cpp
        tests/test_registration.cpp
        tests/test_planner.cpp
        tests/test_reports.cpp
    )
    target_link_libraries(lms_tests PRIVATE lms_core)
    target_compile_options(lms_tests PRIVATE ${LMS_WARNINGS})
    target_compile_definitions(lms_tests PRIVATE
        LMS_SAMPLE_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data"
        LMS_TEST_OUTPUT_DIR="${CMAKE_CURRENT_BINARY_DIR}/test_output"
    )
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
        src/gui/AdminPage.h
        src/gui/AdminPage.cpp
        src/gui/FacultyPage.h
        src/gui/FacultyPage.cpp
        src/gui/GuiUtil.h
        src/gui/GuiUtil.cpp
        src/gui/LoginPage.h
        src/gui/LoginPage.cpp
        src/gui/MainWindow.h
        src/gui/MainWindow.cpp
        src/gui/StudentPage.h
        src/gui/StudentPage.cpp
        src/gui/Theme.h
        src/gui/Theme.cpp
    )
    target_link_libraries(LMSPlanner PRIVATE lms_core Qt6::Widgets)
    target_compile_options(LMSPlanner PRIVATE ${LMS_WARNINGS})
    # The sample data is copied next to the program on its first run.
    target_compile_definitions(LMSPlanner PRIVATE
        LMS_SAMPLE_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data"
    )
endif()
