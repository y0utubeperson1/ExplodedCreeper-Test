@echo off
REM ============================================================================
REM ABadAvatar Velocity Injector Build Script
REM ============================================================================
REM
REM Prerequisites:
REM   1. MinGW-w64 (g++ compiler) - tested with Qt's mingw1310_64
REM   2. Qt 6.x (for QtCore library)
REM   3. Botan 3.x crypto library
REM
REM Expected installation paths (modify below if different):
REM   - MinGW: C:\Qt\Tools\mingw1310_64
REM   - Qt: C:\Qt\6.10.1\mingw_64
REM   - Botan: C:\botan
REM
REM ============================================================================

echo ============================================================================
echo ABadAvatar Velocity Injector Build Script
echo ============================================================================
echo.

REM ============================================================================
REM CONFIGURATION - Modify these paths for your system
REM ============================================================================
set MINGW_PATH=C:\Qt\Tools\mingw1310_64\bin
set QT_PATH=C:\Qt\6.10.1\mingw_64
set BOTAN_PATH=C:\botan

REM Add to PATH
set PATH=%MINGW_PATH%;%QT_PATH%\bin;%BOTAN_PATH%\bin;%PATH%

REM ============================================================================
REM Verify prerequisites
REM ============================================================================
echo [1/4] Checking prerequisites...

where g++ >nul 2>&1
if %ERRORLEVEL% neq 0 (
    echo ERROR: g++ not found!
    echo Please install MinGW-w64 and update MINGW_PATH in this script.
    echo.
    echo Download MinGW: https://www.mingw-w64.org/
    echo Or install via Qt installer: https://www.qt.io/download
    goto :error
)
echo       g++ found: OK

if not exist "%QT_PATH%\include\QtCore" (
    echo ERROR: Qt not found at %QT_PATH%
    echo Please install Qt 6.x and update QT_PATH in this script.
    goto :error
)
echo       Qt found: OK

if not exist "%BOTAN_PATH%\include\botan-3" (
    echo ERROR: Botan not found at %BOTAN_PATH%
    echo Please install Botan 3.x and update BOTAN_PATH in this script.
    echo.
    echo Download Botan: https://botan.randombit.net/
    goto :error
)
echo       Botan found: OK

if not exist "Velocity\XboxInternals\build\XboxInternals-Win\release\libXboxInternals.a" (
    echo ERROR: XboxInternals library not found!
    echo The prebuilt library should be at:
    echo   Velocity\XboxInternals\build\XboxInternals-Win\release\libXboxInternals.a
    goto :error
)
echo       XboxInternals library found: OK
echo.

REM ============================================================================
REM Build velocity_inject_v4.exe (recommended - hardcoded block positions)
REM ============================================================================
echo [2/4] Building velocity_inject_v4.exe (hardcoded block positions)...

g++ -std=c++20 -O2 ^
    -I. ^
    -I"Velocity/XboxInternals" ^
    -I"%BOTAN_PATH%/include/botan-3" ^
    -I"%QT_PATH%/include" ^
    -I"%QT_PATH%/include/QtCore" ^
    -DUNICODE -D_UNICODE -DWIN32 ^
    -o velocity_inject_v4.exe ^
    velocity_inject_v4.cpp ^
    -L"Velocity/XboxInternals/build/XboxInternals-Win/release" ^
    -L"%BOTAN_PATH%/lib" ^
    -L"%QT_PATH%/lib" ^
    -lXboxInternals ^
    -lbotan-3 ^
    -lQt6Core ^
    -lws2_32 ^
    -static-libgcc -static-libstdc++

if %ERRORLEVEL% equ 0 (
    echo       velocity_inject_v4.exe: OK
) else (
    echo       velocity_inject_v4.exe: FAILED
    goto :error
)

REM ============================================================================
REM Build velocity_inject_v2.exe (standard injection)
REM ============================================================================
echo [3/4] Building velocity_inject_v2.exe (standard injection)...

g++ -std=c++20 -O2 ^
    -I. ^
    -I"Velocity/XboxInternals" ^
    -I"%BOTAN_PATH%/include/botan-3" ^
    -I"%QT_PATH%/include" ^
    -I"%QT_PATH%/include/QtCore" ^
    -DUNICODE -D_UNICODE -DWIN32 ^
    -o velocity_inject_v2.exe ^
    velocity_inject_v2.cpp ^
    -L"Velocity/XboxInternals/build/XboxInternals-Win/release" ^
    -L"%BOTAN_PATH%/lib" ^
    -L"%QT_PATH%/lib" ^
    -lXboxInternals ^
    -lbotan-3 ^
    -lQt6Core ^
    -lws2_32 ^
    -static-libgcc -static-libstdc++

if %ERRORLEVEL% equ 0 (
    echo       velocity_inject_v2.exe: OK
) else (
    echo       velocity_inject_v2.exe: FAILED
    goto :error
)

REM ============================================================================
REM Copy to debug_tools folder
REM ============================================================================
echo [4/4] Copying executables to debug_tools...

if exist "..\debug_tools" (
    copy /Y velocity_inject_v4.exe "..\debug_tools\" >nul
    copy /Y velocity_inject_v2.exe "..\debug_tools\" >nul
    echo       Copied to ..\debug_tools\
)

echo.
echo ============================================================================
echo BUILD SUCCESSFUL!
echo ============================================================================
echo.
echo Created executables:
echo   - velocity_inject_v4.exe (recommended - forces block 3, flags 0x20)
echo   - velocity_inject_v2.exe (standard Velocity injection)
echo.
echo IMPORTANT: When running these executables, you need the DLLs in PATH:
echo   - Qt6Core.dll (from %QT_PATH%\bin)
echo   - botan-3.dll (from %BOTAN_PATH%\bin)
echo   - MinGW runtime DLLs (from %MINGW_PATH%)
echo.
echo Use run_inject.bat to run with proper DLL paths.
echo.
goto :end

:error
echo.
echo ============================================================================
echo BUILD FAILED!
echo ============================================================================
echo.
pause
exit /b 1

:end
pause
