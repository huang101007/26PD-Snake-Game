@echo off
setlocal
cd /d "%~dp0"
call raylib-path.bat
if errorlevel 1 exit /b 1
set "output=build"
if not "%~1"=="" set "output=%~1"
if not exist "%output%" mkdir "%output%"
if not exist "%output%" exit /b 1
if not exist "%output%\assets" mkdir "%output%\assets"
copy /y assets\*.png "%output%\assets\" >nul
if errorlevel 1 exit /b 1
g++ -std=c++17 -Wall -Wextra -Wpedantic -O2 -isystem "%RAYLIB_SRC%" src\main.cpp src\app.cpp src\net.cpp src\render.cpp src\game.cpp src\map.cpp src\items.cpp "%raylib%" -lopengl32 -lgdi32 -lwinmm -lws2_32 -static -mwindows -o "%output%\CoilClash.exe"
exit /b %errorlevel%
