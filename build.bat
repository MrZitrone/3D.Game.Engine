@echo off
setlocal enabledelayedexpansion

echo =============================================
echo   3D Engine - Build Script
echo =============================================
echo.

REM Add MSYS2/MinGW to PATH to ensure g++ and its DLLs can be located
set "MINGW_PATH=C:\msys64\mingw64\bin"
if exist "%MINGW_PATH%\g++.exe" (
    set "PATH=%MINGW_PATH%;%PATH%"
    echo Found MinGW compiler at: %MINGW_PATH%
) else (
    REM Try to see if g++ is already in the system PATH
    where g++ >nul 2>nul
    if !ERRORLEVEL! neq 0 (
        echo ERROR: MinGW g++.exe could not be found.
        echo Please ensure MSYS2 is installed at C:\msys64 and mingw-w64-x86_64-gcc is installed,
        echo or that g++ is available in your PATH.
        exit /b 1
    )
    echo Found g++ in system PATH.
)

echo.
echo Compiling main.cpp ...
echo.

g++ -O5 -ffast-math -Ofast -march=native -mtune=native -std=c++17 -static -static-libgcc -static-libstdc++ -o engine.exe main.cpp mesh.cpp renderer.cpp opengl_lite.cpp physics.cpp particles.cpp -lgdi32 -luser32 -lopengl32 -lwinmm -mwindows

if %ERRORLEVEL% neq 0 (
    echo.
    echo *** COMPILATION FAILED ***
    exit /b %ERRORLEVEL%
)

echo.
echo =============================================
echo   SUCCESS: engine.exe created!
echo =============================================
echo To run the engine, simply execute: engine.exe
echo =============================================
REM Run this for the exe file compailing!
:: $env:PATH += ";C:\msys64\mingw64\bin"; g++ -O2 -std=c++17 -static -static-libgcc -static-libstdc++ -o engine.exe main.cpp -lgdi32 -luser32 -mwindows
:: $env:PATH += ";C:\msys64\mingw64\bin"; g++ -O3 -ffast-math -Ofast -march=native -mtune=native -std=c++17 -static -static-libgcc -static-libstdc++  -o engine.exe main.cpp -lgdi32 -luser32 -mwindows