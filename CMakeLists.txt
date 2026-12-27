# Optional build config for "Open Folder" in Visual Studio 2026 (CMake).
# Delete it if you only want the source files; it changes nothing at runtime.
cmake_minimum_required(VERSION 3.20)
project(JungleChess LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Core files already in the repo. A's four implementation files are picked up
# automatically as soon as member A uploads them (no CMake edit needed).
set(CORE_SRCS main.cpp GameController.cpp Renderer.cpp)
set(MODEL_SRCS "")
foreach(f piece.cpp board.cpp game.cpp saveload.cpp)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${f}")
        list(APPEND MODEL_SRCS ${f})
    else()
        message(WARNING "Missing Model file: ${f} - member A has not uploaded it yet")
    endif()
endforeach()

add_executable(jungle ${CORE_SRCS} ${MODEL_SRCS})

# Audio is enabled automatically by Renderer.h when RENDERER_USE_RAYLIB is set.
# Add RENDERER_NO_AUDIO here only if your raylib lacks the raudio module.
target_compile_definitions(jungle PRIVATE RENDERER_USE_RAYLIB)

# raylib offline package installed on this machine; teammates should change
# these two paths to their own raylib location (or use find_package(raylib)).
set(RAYLIB_SRC "D:/raylib-install-offline/raylib-test/build/external/raylib-master/src")
set(RAYLIB_LIB "D:/raylib-install-offline/raylib-test/bin/Debug")
target_include_directories(jungle PRIVATE ${RAYLIB_SRC})
target_link_directories(jungle PRIVATE ${RAYLIB_LIB})
target_link_libraries(jungle PRIVATE raylib winmm opengl32 gdi32 user32 shell32)

# Put the exe in the source folder so assets/ sits right next to it.
set_target_properties(jungle PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}")
foreach(cfg DEBUG RELEASE RELWITHDEBINFO MINSIZEREL)
    set_target_properties(jungle PROPERTIES RUNTIME_OUTPUT_DIRECTORY_${cfg} "${CMAKE_SOURCE_DIR}")
endforeach()

# Teammates' files contain UTF-8 Chinese comments; MSVC defaults to codepage 936.
if(MSVC)
    target_compile_options(jungle PRIVATE /utf-8)
endif()
