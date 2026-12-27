# Optional build config for "Open Folder" in Visual Studio (CMake).
# ⚠️ 2026-12-27: paths fixed for Kylie's machine (raylib offline package lives in
#    Desktop\C++\raylib-test); Model implementation stand-ins added to the file
#    list (piece/board/game/saveload .cpp —— replace with A's real files later).
cmake_minimum_required(VERSION 3.20)
project(JungleChess LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 14)

add_executable(jungle
    main.cpp
    GameController.cpp
    moveprovider.cpp
    Renderer.cpp
    piece.cpp
    board.cpp
    game.cpp
    saveload.cpp
    skill.cpp
)

target_compile_definitions(jungle PRIVATE RENDERER_USE_RAYLIB)

# raylib offline package on this machine
set(RAYLIB_SRC "C:/Users/Kylie/Desktop/C++/raylib-test/build/external/raylib-master/src")
set(RAYLIB_LIB "C:/Users/Kylie/Desktop/C++/raylib-test/bin/Debug")
target_include_directories(jungle PRIVATE ${RAYLIB_SRC})
target_link_directories(jungle PRIVATE ${RAYLIB_LIB})
target_link_libraries(jungle PRIVATE raylib winmm opengl32 gdi32 user32 shell32)

# Teammates' files contain UTF-8 Chinese comments; MSVC defaults to codepage 936
if(MSVC)
    target_compile_options(jungle PRIVATE /utf-8)
endif()
