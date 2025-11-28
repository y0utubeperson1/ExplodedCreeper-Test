@echo off
REM Build Stage 0/1 ROP chain for ABadAvatar exploit using XePatcher
REM This assembles the actual .asm source files
REM Use --no-pause flag to skip pause commands (for automation)

set NO_PAUSE=0
if "%1"=="--no-pause" set NO_PAUSE=1

echo ============================================================================
echo ABadAvatar Stage 0/1 Builder
echo Using XePatcher to assemble ROP chain from source
echo ============================================================================
echo.

set XEPATCHER="%~dp0XePatcher\XePatcher.exe"
set ASM_SOURCE=C:\Users\User\Downloads\ABadAvatar
set OUTPUT_DIR=%~dp0res_output

REM Check if XePatcher exists
if not exist %XEPATCHER% (
    echo ERROR: XePatcher.exe not found at %XEPATCHER%
    if %NO_PAUSE%==0 pause
    exit /b 1
)

REM Check if source exists
if not exist "%ASM_SOURCE%\Stage1\Avatar\BadUpdateExploit.asm" (
    echo ERROR: Source not found at %ASM_SOURCE%
    echo Please ensure ABadAvatar source is at: %ASM_SOURCE%
    if %NO_PAUSE%==0 pause
    exit /b 1
)

REM Create output directory
if not exist "%OUTPUT_DIR%" mkdir "%OUTPUT_DIR%"

echo [1/2] Assembling Stage0.asm (simple ROP chain)...
%XEPATCHER% -p "%ASM_SOURCE%\Stage1\Avatar\Stage0.asm" -proc ppc --defsym RETAIL_BUILD=1 --defsym AVATAR=1 --include "%ASM_SOURCE%\Common" --include "%ASM_SOURCE%\Stage1\Avatar"

if %ERRORLEVEL% NEQ 0 (
    echo.
    echo Stage0.asm assembly FAILED
    if %NO_PAUSE%==0 pause
    exit /b 1
)

REM Check if output was created
if exist "%ASM_SOURCE%\Stage1\Avatar\Stage0.bin" (
    echo    Output: Stage0.bin created
    copy "%ASM_SOURCE%\Stage1\Avatar\Stage0.bin" "%OUTPUT_DIR%\Stage0.bin" /Y
) else (
    echo    WARNING: Stage0.bin not found
)

echo.
echo [2/2] Assembling BadUpdateExploit.asm (full ROP chain)...
%XEPATCHER% -p "%ASM_SOURCE%\Stage1\Avatar\BadUpdateExploit.asm" -proc ppc --defsym RETAIL_BUILD=1 --defsym AVATAR=1 --include "%ASM_SOURCE%\Common" --include "%ASM_SOURCE%\Stage1\Avatar"

if %ERRORLEVEL% NEQ 0 (
    echo.
    echo BadUpdateExploit.asm assembly FAILED
    if %NO_PAUSE%==0 pause
    exit /b 1
)

REM Check if output was created
if exist "%ASM_SOURCE%\Stage1\Avatar\BadUpdateExploit.bin" (
    echo    Output: BadUpdateExploit.bin created
    copy "%ASM_SOURCE%\Stage1\Avatar\BadUpdateExploit.bin" "%OUTPUT_DIR%\BadUpdateExploit.bin" /Y

    REM Show file info
    echo.
    echo    File size:
    for %%A in ("%OUTPUT_DIR%\BadUpdateExploit.bin") do echo    %%~zA bytes
) else (
    echo    WARNING: BadUpdateExploit.bin not found
)

echo.
echo ============================================================================
echo BUILD COMPLETE
echo ============================================================================
echo.
echo Output files in: %OUTPUT_DIR%
echo.
echo The BadUpdateExploit.bin contains the ROP chain that should be inserted
echo at offset 0x2200 in the STRB data of the avatar.
echo.
if %NO_PAUSE%==0 pause
