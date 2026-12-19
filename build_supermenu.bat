@echo off
setlocal EnableExtensions
title SuperMenu build helper

rem ============================================================
rem  Put this file in the "New folder (2)" folder, next to "menu".
rem  It checks everything, fixes what is safe to fix, then builds.
rem  It never touches your game folders.
rem ============================================================

set "HERE=%~dp0"
if "%HERE:~-1%"=="\" set "HERE=%HERE:~0,-1%"
set "SRCDIR=%HERE%\menu"
set "VM=%USERPROFILE%\Downloads\vicemenu"
set "LOG=%HERE%\build-log.txt"

echo ============================================================
echo   SuperMenu build helper
echo ============================================================
echo.

rem ---------- 1. source files ----------
echo [1/7] Checking your source files...
if not exist "%SRCDIR%\supermenu.cpp" goto :nosrc
echo       Found: %SRCDIR%\supermenu.cpp
echo.

rem ---------- 2. vicemenu folder ----------
echo [2/7] Looking for the vicemenu folder...
if exist "%VM%\CMakeLists.txt" goto :vmok
echo       Not found at: %VM%
set /p VM=Type the full path of your vicemenu folder: 
if not exist "%VM%\CMakeLists.txt" goto :novm
:vmok
echo       Found: %VM%
echo.

rem ---------- 3. build tools ----------
echo [3/7] Checking build tools...
where cmake >nul 2>nul
if not errorlevel 1 goto :cmakeok
if exist "%ProgramFiles%\CMake\bin\cmake.exe" set "PATH=%ProgramFiles%\CMake\bin;%PATH%"
where cmake >nul 2>nul
if not errorlevel 1 goto :cmakeok
echo       PROBLEM: CMake is not installed or not found.
echo       FIX: run this once:   winget install Kitware.CMake
echo            then close this window and run this file again.
goto :fail
:cmakeok
echo       CMake: OK

set "VSW=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
set "VSPATH="
if exist "%VSW%" "%VSW%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath > "%TEMP%\vspath.txt" 2>nul
if exist "%TEMP%\vspath.txt" set /p VSPATH=<"%TEMP%\vspath.txt"
if defined VSPATH goto :vsok
echo       PROBLEM: the Visual Studio C++ tools were not found.
echo       FIX: open the "Visual Studio Installer" app, click Modify,
echo            tick "Desktop development with C++", install, then run this again.
goto :fail
:vsok
echo       Visual Studio C++ tools: OK
echo.

rem ---------- 4. where does CMake expect the source? ----------
echo [4/7] Finding where CMake expects supermenu.cpp...
set "REL=plugins/supermenu.cpp"
set "REL2="
powershell -NoProfile -Command "$m=[regex]::Match([IO.File]::ReadAllText('%VM%\CMakeLists.txt'),'[\w/.\\-]*supermenu\.cpp'); if($m.Success){$m.Value}" > "%TEMP%\rel.txt" 2>nul
if exist "%TEMP%\rel.txt" set /p REL2=<"%TEMP%\rel.txt"
if defined REL2 set "REL=%REL2%"
set "REL=%REL:/=\%"
if "%REL:~0,1%"=="\" set "REL=%REL:~1%"
set "DEST=%VM%\%REL%"
for %%F in ("%DEST%") do set "DESTDIR=%%~dpF"
if "%DESTDIR:~-1%"=="\" set "DESTDIR=%DESTDIR:~0,-1%"
echo       CMake wants:  %DEST%
echo.

rem ---------- 5. copy files into place ----------
echo [5/7] Putting your files where CMake can see them...
if not exist "%DESTDIR%" mkdir "%DESTDIR%"
if not exist "%DEST%" goto :docopy
fc /b "%SRCDIR%\supermenu.cpp" "%DEST%" >nul 2>nul
if not errorlevel 1 goto :samefile
for /f %%T in ('powershell -NoProfile -Command "Get-Date -Format yyyyMMdd-HHmmss"') do set "STAMP=%%T"
copy /y "%DEST%" "%DEST%.%STAMP%.bak" >nul
echo       Backed up the older copy as supermenu.cpp.%STAMP%.bak
:docopy
copy /y "%SRCDIR%\supermenu.cpp" "%DEST%" >nul
echo       Copied supermenu.cpp
goto :copyfolders
:samefile
echo       supermenu.cpp is already up to date there

:copyfolders
for %%D in (core mods spawners ui) do if exist "%SRCDIR%\%%D" robocopy "%SRCDIR%\%%D" "%DESTDIR%\%%D" /E /XO /NFL /NDL /NJH /NJS /NP >nul
echo       Copied helper folders: core, mods, spawners, ui  (newer files are never overwritten)

set "MISSING=0"
for %%H in (core\feature_registry.h core\game_adapter.h ui\theme.h ui\components.h ui\slider_input.h spawners\font_catalog.h spawners\player\player_mods.h) do if not exist "%DESTDIR%\%%H" echo       MISSING FILE: %%H & set "MISSING=1"
if not exist "%VM%\sdk\inc\main.h" echo       MISSING FILE: %VM%\sdk\inc\main.h & set "MISSING=1"
if not exist "%VM%\sdk\inc\natives.h" echo       MISSING FILE: %VM%\sdk\inc\natives.h & set "MISSING=1"
if "%MISSING%"=="1" echo       WARNING: the files above are needed. The build will probably fail until they are in place.
echo.

rem ---------- 6. configure ----------
echo [6/7] Setting up the build (CMake)...
cmake -S "%VM%" -B "%VM%\build" -A x64 > "%LOG%" 2>&1
if not errorlevel 1 goto :cfgok
echo       First try failed. Clearing the old build cache and trying once more...
if exist "%VM%\build" rmdir /s /q "%VM%\build"
cmake -S "%VM%" -B "%VM%\build" -A x64 > "%LOG%" 2>&1
if errorlevel 1 goto :cfgfail
:cfgok
echo       Setup: OK
echo.

rem ---------- 7. build ----------
echo [7/7] Compiling (this can take a minute)...
cmake --build "%VM%\build" --config Release > "%LOG%" 2>&1
if errorlevel 1 goto :buildfail
echo       Compile: OK
echo.

set "OUT="
for /f "delims=" %%O in ('dir /s /b "%VM%\SuperMenu.asi" "%VM%\SuperMenu.dll" 2^>nul') do if not defined OUT set "OUT=%%O"
if not defined OUT goto :noout
copy /y "%OUT%" "%HERE%\SuperMenu.asi" >nul
echo ============================================================
echo   DONE!
echo   Built file:  %OUT%
echo   Copy saved:  %HERE%\SuperMenu.asi
echo   (a .dll and .asi are the same thing, just renamed)
echo ============================================================
goto :end

:nosrc
echo       PROBLEM: could not find menu\supermenu.cpp
echo       FIX: save this .bat file in the "New folder (2)" folder, right next to the "menu" folder.
goto :fail

:novm
echo       PROBLEM: that folder has no CMakeLists.txt in it.
echo       FIX: run this again and type the folder that holds CMakeLists.txt.
goto :fail

:cfgfail
echo.
echo       PROBLEM: CMake could not set up the build. The important lines:
echo       ------------------------------------------------------------
findstr /i /c:"error" /c:"cannot" /c:"could not" /c:"not found" "%LOG%"
echo       ------------------------------------------------------------
echo       Full details are saved in: %LOG%
echo       Send me those lines and I will tell you the fix.
goto :fail

:buildfail
echo.
echo       PROBLEM: the compiler stopped with errors. The important lines:
echo       ------------------------------------------------------------
findstr /i /c:"error C" /c:"fatal error" /c:"error LNK" /c:"error MSB" "%LOG%"
echo       ------------------------------------------------------------
echo       Full details are saved in: %LOG%
echo       Send me the first few lines above and I will fix the code.
goto :fail

:noout
echo       The build said OK, but I could not find SuperMenu.asi or SuperMenu.dll.
echo       Search for the newest .dll or .asi inside: %VM%\build
echo       or send me:  dir /s /b "%VM%\build\*.dll"
goto :fail

:fail
echo.
pause
exit /b 1

:end
echo.
pause
exit /b 0
