cmake_minimum_required(VERSION 3.21)
project(SudokuAILab VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(MSVC)
    add_compile_options(/Zc:__cplusplus)
endif()

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Qt6 6.4 COMPONENTS Quick QuickControls2 Concurrent REQUIRED)
qt_standard_project_setup()

qt_add_executable(sudoku_solver
    src/app/main.cpp
    src/app/SolverController.cpp
    src/app/SolverController.hpp
    src/sudoku.cpp
    src/solvers.cpp
    src/replay.cpp
    src/features.cpp
)

target_include_directories(sudoku_solver PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/src/app
)

set(QML_DIR ${CMAKE_SOURCE_DIR}/qml)
set(QML_FILE_LIST
    Main.qml
    Theme.qml
    AppButton.qml
    PuzzlePicker.qml
    SudokuCell.qml
    SudokuBoard.qml
    BarChart.qml
    SolverPage.qml
    ComparePage.qml
)

set_source_files_properties(${QML_DIR}/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

set(QML_SOURCES "")
foreach(f ${QML_FILE_LIST})
    list(APPEND QML_SOURCES ${QML_DIR}/${f})
    set_source_files_properties(${QML_DIR}/${f} PROPERTIES QT_RESOURCE_ALIAS ${f})
endforeach()

qt_add_qml_module(sudoku_solver
    URI SudokuLab
    VERSION 1.0
    RESOURCE_PREFIX /
    QML_FILES ${QML_SOURCES}
)

file(GLOB_RECURSE PUZZLE_FILES ${CMAKE_SOURCE_DIR}/puzzles/*.txt)
qt_add_resources(sudoku_solver puzzle_files
    PREFIX /puzzles
    BASE ${CMAKE_SOURCE_DIR}/puzzles
    FILES ${PUZZLE_FILES}
)

target_link_libraries(sudoku_solver PRIVATE Qt6::Quick Qt6::Concurrent)
set_target_properties(sudoku_solver PROPERTIES
    WIN32_EXECUTABLE TRUE
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/app"
)

if(WIN32)
    get_target_property(_qmake_exe Qt6::qmake IMPORTED_LOCATION)
    if(_qmake_exe)
        get_filename_component(_qt_bin_dir "${_qmake_exe}" DIRECTORY)
        find_program(WINDEPLOYQT_EXECUTABLE windeployqt HINTS "${_qt_bin_dir}" NO_DEFAULT_PATH)
        if(WINDEPLOYQT_EXECUTABLE)
            get_filename_component(_cxx_bin_dir "${CMAKE_CXX_COMPILER}" DIRECTORY)
            add_custom_command(TARGET sudoku_solver POST_BUILD
                COMMAND "${CMAKE_COMMAND}" -E env "PATH=${_qt_bin_dir};${_cxx_bin_dir};$ENV{PATH}"
                    "${WINDEPLOYQT_EXECUTABLE}"
                    $<IF:$<CONFIG:Debug>,--debug,--release>
                    --no-translations
                    --no-opengl-sw
                    --skip-plugin-types qmltooling
                    --qmldir "${CMAKE_SOURCE_DIR}/qml"
                    "$<TARGET_FILE:sudoku_solver>"
                COMMENT "Deploying Qt runtime dependencies for sudoku_solver"
            )
        endif()
    endif()
endif()
