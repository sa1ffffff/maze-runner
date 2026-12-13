@echo off
cd /d "%~dp0"
REM needs MSYS2 UCRT64 g++ and raylib (pacman -S mingw-w64-ucrt-x86_64-raylib)

set FLAGS=-std=c++17 -O2 -Wall
set LIBS=-lraylib -static-libgcc -static-libstdc++

g++ %FLAGS% main.cpp maze.cpp unionfind.cpp quadtree.cpp astar.cpp -o MazeRunner.exe %LIBS%
if errorlevel 1 goto fail

g++ %FLAGS% tests.cpp maze.cpp unionfind.cpp quadtree.cpp astar.cpp -o tests.exe %LIBS%
if errorlevel 1 goto fail

echo Build OK. Run MazeRunner.exe (game) or tests.exe (test cases)
goto end

:fail
echo BUILD FAILED

:end

