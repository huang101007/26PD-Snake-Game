@echo off
setlocal
cd /d "%~dp0"
if not defined RAYLIB_SRC set "RAYLIB_SRC=C:\raylib\raylib\src"
if not exist "%RAYLIB_SRC%\raylib.h" (
    echo Set RAYLIB_SRC to the folder with raylib.h and libraylib.a.
    exit /b 1
)
if not exist "%RAYLIB_SRC%\libraylib.a" (
    echo Set RAYLIB_SRC to the folder with raylib.h and libraylib.a.
    exit /b 1
)
set "output=build"
if not "%~1"=="" set "output=%~1"
if not exist "%output%" mkdir "%output%"
if not exist "%output%" exit /b 1
if not exist "%output%\assets" mkdir "%output%\assets"
copy /y assets\*.png "%output%\assets\" >nul
if errorlevel 1 exit /b 1
g++ -std=c++17 -Wall -Wextra -Wpedantic -O2 -isystem "%RAYLIB_SRC%" src\main.cpp src\app.cpp src\render.cpp src\game.cpp src\map.cpp src\items.cpp "%RAYLIB_SRC%\libraylib.a" -lopengl32 -lgdi32 -lwinmm -static -mwindows -o "%output%\CoilClash.exe"
exit /b %errorlevel%
