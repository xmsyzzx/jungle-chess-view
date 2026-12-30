@echo off
rem ============================================================
rem  build.bat —— 一键编译斗兽棋（MSVC + Raylib）
rem  用法：双击运行，或在 VS 开发者命令行里执行。产物：jungle.exe
rem  运行前确保在本目录（D:\doushouqi）下启动，assets 相对路径才能找到
rem ============================================================
cd /d "%~dp0"
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1

rem 先删旧产物：否则编译失败时旧 exe 仍在，"if exist" 会误报 BUILD OK
if exist jungle.exe del jungle.exe

cl /nologo /std:c++17 /EHsc /utf-8 /MDd /DRENDERER_USE_RAYLIB ^
   /I "C:\Users\Kylie\Desktop\C++\raylib-test\build\external\raylib-master\src" ^
   main.cpp GameController.cpp moveprovider.cpp Renderer.cpp piece.cpp board.cpp game.cpp saveload.cpp skill.cpp ^
   /Fe:jungle.exe ^
   /link /LIBPATH:"C:\Users\Kylie\Desktop\C++\raylib-test\bin\Debug" ^
   raylib.lib winmm.lib opengl32.lib gdi32.lib user32.lib shell32.lib

if exist jungle.exe (echo ===BUILD OK: jungle.exe===) else (echo ===BUILD FAILED: see errors above===)
