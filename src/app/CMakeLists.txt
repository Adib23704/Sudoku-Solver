set(QML_DIR ${CMAKE_SOURCE_DIR}/qml)

qt_standard_project_setup()

qt_add_executable(sudoku_lab
    main.cpp
    SolverController.cpp
    ${CMAKE_SOURCE_DIR}/src/sudoku.cpp
    ${CMAKE_SOURCE_DIR}/src/solvers.cpp
    ${CMAKE_SOURCE_DIR}/src/replay.cpp
)

target_include_directories(sudoku_lab PRIVATE ${CMAKE_SOURCE_DIR}/src)

set(QML_FILE_LIST
    Main.qml
    Theme.qml
    AppButton.qml
    PuzzlePicker.qml
    SudokuCell.qml
    SudokuBoard.qml
    ReplayBar.qml
    SolverStats.qml
    BarChart.qml
    HomePage.qml
    SolverPage.qml
    ComparePage.qml
)

set_source_files_properties(${QML_DIR}/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

set(QML_SOURCES "")
foreach(f ${QML_FILE_LIST})
    list(APPEND QML_SOURCES ${QML_DIR}/${f})
    set_source_files_properties(${QML_DIR}/${f} PROPERTIES QT_RESOURCE_ALIAS ${f})
endforeach()

qt_add_qml_module(sudoku_lab
    URI SudokuLab
    VERSION 1.0
    RESOURCE_PREFIX /
    QML_FILES ${QML_SOURCES}
)

file(GLOB_RECURSE PUZZLE_FILES ${CMAKE_SOURCE_DIR}/puzzles/*.txt)
qt_add_resources(sudoku_lab puzzle_files
    PREFIX /puzzles
    BASE ${CMAKE_SOURCE_DIR}/puzzles
    FILES ${PUZZLE_FILES}
)

target_link_libraries(sudoku_lab PRIVATE Qt6::Quick Qt6::Concurrent)
set_target_properties(sudoku_lab PROPERTIES WIN32_EXECUTABLE TRUE)
