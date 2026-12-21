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

echo Embedding app icon...
windres assets/app.rc -O coff -o build/app_res.o
if %ERRORLEVEL% NEQ 0 (
    echo Resource compilation FAILED!
    exit /b %ERRORLEVEL%
)

g++ -std=c++17 -O2 -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers ^
    -DWIN32_LEAN_AND_MEAN -DNOMINMAX ^
    -Isrc src/main.cpp build/app_res.o ^
    -o build/ApexUnderground.exe ^
    -lopengl32 -lgdi32 -luser32 -lwinmm -pthread -static -mwindows
set BUILD_ERR=%ERRORLEVEL%
if exist build\app_res.o del /q build\app_res.o
if %BUILD_ERR% NEQ 0 (
    echo Build FAILED!
    exit /b %BUILD_ERR%
)
echo Build succeeded: build\ApexUnderground.exe
