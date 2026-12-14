cmake_minimum_required(VERSION 3.16)
project(BoardGameQt LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

# Works with Qt 6 and Qt 5
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

# Folder holding the ORIGINAL repo files (BoardGame_Framework.h, the game .h/.cpp files, dic.txt).
# They are compiled as-is and are never modified. Override with -DBGF_DIR=/path/to/BoardGame_A3-main
set(BGF_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../BoardGame_A3-main" CACHE PATH
    "Directory containing BoardGame_Framework.h and the game sources")

if(NOT EXISTS "${BGF_DIR}/BoardGame_Framework.h")
    message(FATAL_ERROR "BoardGame_Framework.h not found in BGF_DIR='${BGF_DIR}'. "
                        "Set -DBGF_DIR=<path to the extracted BoardGame_A3-main folder>.")
endif()

# main.cpp and XO-Windows.cpp from the repo are intentionally NOT listed.
set(GAME_SOURCES
    "${BGF_DIR}/XO_Game.cpp"
    "${BGF_DIR}/SUS_Game.cpp"
    "${BGF_DIR}/FourInARow_Game.cpp"
    "${BGF_DIR}/5x5 _Tic.cpp"          # note: the real file name contains a space
    "${BGF_DIR}/word_Tic_Tac_Toe.cpp"
    "${BGF_DIR}/Misere.cpp"
    "${BGF_DIR}/Diamond.cpp"
    "${BGF_DIR}/FourByFour_Game.cpp"
    "${BGF_DIR}/Pyramid_Game.cpp"
    "${BGF_DIR}/Numerical_Game.cpp"
    "${BGF_DIR}/Infinity_Game.cpp"
    "${BGF_DIR}/Memory_Game.cpp")
set_source_files_properties(${GAME_SOURCES} PROPERTIES SKIP_AUTOGEN ON)

add_executable(BoardGameQt
    main.cpp
    MainWindow.h
    MainWindow.cpp
    GameSession.h
    GameSession.cpp
    ${GAME_SOURCES})

target_include_directories(BoardGameQt PRIVATE "${BGF_DIR}" "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_definitions(BoardGameQt PRIVATE BGF_SOURCE_DIR="${BGF_DIR}")
target_link_libraries(BoardGameQt PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)

if(WIN32)
    set_target_properties(BoardGameQt PROPERTIES WIN32_EXECUTABLE ON)  # no console window
endif()
if(MSVC)
    target_compile_options(BoardGameQt PRIVATE /utf-8)
endif()

# WordBoard opens "dic.txt" from the working directory: ship a copy next to the executable.
add_custom_command(TARGET BoardGameQt POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${BGF_DIR}/dic.txt" "$<TARGET_FILE_DIR:BoardGameQt>/dic.txt")
