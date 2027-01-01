@echo off
setlocal
cd /d "%~dp0"
if not exist build mkdir build
g++ -std=c++17 -Wall -Wextra -Wpedantic -Isrc tests\core_test.cpp src\game.cpp src\items.cpp src\map.cpp -o build\core_test.exe
if not "%errorlevel%"=="0" exit /b 1
build\core_test.exe
if not "%errorlevel%"=="0" exit /b 1
if /i "%~1"=="core" exit /b 0
call raylib-path.bat
if not "%errorlevel%"=="0" exit /b 1
g++ -std=c++17 -Wall -Wextra -Wpedantic -Isrc -isystem "%RAYLIB_SRC%" tests\app_test.cpp src\app.cpp src\net.cpp src\game.cpp src\items.cpp src\map.cpp "%raylib%" -lopengl32 -lgdi32 -lwinmm -lws2_32 -static -o build\app_test.exe
if not "%errorlevel%"=="0" exit /b 1
build\app_test.exe
exit /b %errorlevel%
