@echo off
if not defined RAYLIB_SRC if exist "build\raylib-5.5_win64_mingw-w64\include\raylib.h" set "RAYLIB_SRC=build\raylib-5.5_win64_mingw-w64\include"
if not defined RAYLIB_SRC set "RAYLIB_SRC=C:\raylib\raylib\src"
if not exist "%RAYLIB_SRC%\raylib.h" (
    echo Set RAYLIB_SRC to the folder with raylib.h and libraylib.a.
    exit /b 1
)
set "raylib=%RAYLIB_SRC%\libraylib.a"
if not exist "%raylib%" set "raylib=%RAYLIB_SRC%\..\lib\libraylib.a"
if not exist "%raylib%" (
    echo Set RAYLIB_SRC to the folder with raylib.h and libraylib.a.
    exit /b 1
)
exit /b 0
