@echo off
setlocal
echo Building Apex Underground...

where g++ >nul 2>nul
if %ERRORLEVEL% NEQ 0 (
    for /f "delims=" %%I in ('dir /b /s "%LOCALAPPDATA%\Microsoft\WinGet\Packages\*WinLibs*\g++.exe" 2^>nul') do (
        set "PATH=%%~dpI;%PATH%"
        goto :found
    )
)
:found

where g++ >nul 2>nul
if %ERRORLEVEL% NEQ 0 (
    echo ERROR: g++ not found. Please restart your terminal or install WinLibs.
    exit /b 1
)

if not exist build mkdir build
g++ -std=c++17 -O2 -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers ^
    -DWIN32_LEAN_AND_MEAN -DNOMINMAX ^
    -Isrc src/main.cpp ^
    -o build/ApexUnderground.exe ^
    -lopengl32 -lgdi32 -luser32 -lwinmm -pthread -static -mwindows
if %ERRORLEVEL% NEQ 0 (
    echo Build FAILED!
    exit /b %ERRORLEVEL%
)
echo Build succeeded: build\ApexUnderground.exe
