@echo off
REM ============================================================================
REM Run velocity_inject with proper DLL paths
REM ============================================================================
REM
REM Usage: run_inject.bat <version> <clean_profile> <avatar_con> <output_profile>
REM
REM Example:
REM   run_inject.bat v4 clean_profile.bin modified_avatar.bin output_profile
REM
REM ============================================================================

REM Configuration - same as build_all.bat
set MINGW_PATH=C:\Qt\Tools\mingw1310_64\bin
set QT_PATH=C:\Qt\6.10.1\mingw_64
set BOTAN_PATH=C:\botan

REM Add DLL paths
set PATH=%MINGW_PATH%;%QT_PATH%\bin;%BOTAN_PATH%\bin;%PATH%

if "%1"=="" (
    echo Usage: run_inject.bat ^<version^> ^<clean_profile^> ^<avatar_con^> ^<output_profile^>
    echo.
    echo Versions:
    echo   v2 - Standard Velocity injection
    echo   v4 - Hardcoded block positions (recommended)
    echo.
    echo Example:
    echo   run_inject.bat v4 clean_profile.bin modified_avatar.bin output_profile
    goto :end
)

if "%1"=="v2" (
    echo Running velocity_inject_v2.exe...
    velocity_inject_v2.exe %2 %3 %4
    goto :end
)

if "%1"=="v4" (
    echo Running velocity_inject_v4.exe...
    velocity_inject_v4.exe %2 %3 %4
    goto :end
)

echo Unknown version: %1
echo Use v2 or v4

:end
