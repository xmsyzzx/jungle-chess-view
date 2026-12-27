# Optional build config: "Open Folder" in Visual Studio (CMake).
# Delete it if you only want the source files; it changes nothing at runtime.
cmake_minimum_required(VERSION 3.20)
project(JungleChess LANGUAGES CXX)

# C++17: GameController.h uses an inline static constexpr button table,
# and build.bat also compiles with /std:c++17.
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(jungle
    main.cpp
    GameController.cpp
    Renderer.cpp
    piece.cpp
    board.cpp
    game.cpp
    saveload.cpp
)

target_compile_definitions(jungle PRIVATE RENDERER_USE_RAYLIB)

# Locate the offline raylib package: check both teammates' machines.
# Add your own path to this list if it is somewhere else.
set(RAYLIB_SRC "")
set(RAYLIB_LIB "")
foreach(base
        "D:/raylib-install-offline/raylib-test"
        "C:/Users/Kylie/Desktop/C++/raylib-test")
    if(EXISTS "${base}/build/external/raylib-master/src/raylib.h")
        set(RAYLIB_SRC "${base}/build/external/raylib-master/src")
        set(RAYLIB_LIB "${base}/bin/Debug")
        break()
    endif()
endforeach()

if(NOT RAYLIB_SRC)
    message(WARNING "raylib not found: set RAYLIB_SRC / RAYLIB_LIB manually")
endif()
target_include_directories(jungle PRIVATE ${RAYLIB_SRC})
target_link_directories(jungle PRIVATE ${RAYLIB_LIB})
target_link_libraries(jungle PRIVATE raylib winmm opengl32 gdi32 user32 shell32)

# Put the exe next to assets/ (runtime texture/sound paths are relative).
set_target_properties(jungle PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}")
foreach(cfg DEBUG RELEASE RELWITHDEBINFO MINSIZEREL)
    set_target_properties(jungle PROPERTIES RUNTIME_OUTPUT_DIRECTORY_${cfg} "${CMAKE_SOURCE_DIR}")
endforeach()

# Teammates' files contain UTF-8 Chinese comments; MSVC defaults to codepage 936.
# /MDd matches the Debug raylib.lib in bin/Debug (avoids LNK4098/4217 noise).
if(MSVC)
    target_compile_options(jungle PRIVATE /utf-8 /MDd)
endif()
