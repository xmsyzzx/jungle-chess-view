# Optional build config for "Open Folder" in Visual Studio 2026 (CMake).
# NOT committed to the repo - delete it if you only want the source files.
cmake_minimum_required(VERSION 3.20)
project(JungleChess LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 14)

# A's implementation files are still missing from the repo; add them to this
# list once uploaded: piece.cpp board.cpp game.cpp saveload.cpp
add_executable(jungle
    main.cpp
    GameController.cpp
    Renderer.cpp
)

target_compile_definitions(jungle PRIVATE RENDERER_USE_RAYLIB)

# raylib offline package already installed on this machine
set(RAYLIB_SRC "D:/raylib-install-offline/raylib-test/build/external/raylib-master/src")
set(RAYLIB_LIB "D:/raylib-install-offline/raylib-test/bin/Debug")
target_include_directories(jungle PRIVATE ${RAYLIB_SRC})
target_link_directories(jungle PRIVATE ${RAYLIB_LIB})
target_link_libraries(jungle PRIVATE raylib winmm opengl32 gdi32 user32 shell32)

# Teammates' files contain UTF-8 Chinese comments; MSVC defaults to codepage 936
if(MSVC)
    target_compile_options(jungle PRIVATE /utf-8)
endif()
