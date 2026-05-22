@echo off
setlocal enabledelayedexpansion

set PROJECT_DIR=%~dp0
set PROJECT_DIR=%PROJECT_DIR:~0,-1%
set MSYS2_BASH="%PROJECT_DIR%\msys2\usr\bin\bash.exe"

echo Cleaning previous build...
if exist "%PROJECT_DIR%\Makefile" del "%PROJECT_DIR%\Makefile" 2>nul
if exist "%PROJECT_DIR%\Makefile.Release" del "%PROJECT_DIR%\Makefile.Release" 2>nul
if exist "%PROJECT_DIR%\Makefile.Debug" del "%PROJECT_DIR%\Makefile.Debug" 2>nul
if exist "%PROJECT_DIR%\.qmake.stash" del "%PROJECT_DIR%\.qmake.stash" 2>nul
if exist "%PROJECT_DIR%\release" rmdir /s /q "%PROJECT_DIR%\release" 2>nul
if exist "%PROJECT_DIR%\debug" rmdir /s /q "%PROJECT_DIR%\debug" 2>nul

echo Running qmake...
%MSYS2_BASH% -l -c "export PATH=/mingw64/bin:/usr/bin:\$PATH && cd '%PROJECT_DIR:\=/%' && qmake-qt5 attendance_system.pro"

echo Fixing MOC path (adding quotes for spaces)...
powershell -ExecutionPolicy Bypass -File "%PROJECT_DIR%\fix_moc.ps1"

echo Building...
%MSYS2_BASH% -l -c "export PATH=/mingw64/bin:/usr/bin:\$PATH && cd '%PROJECT_DIR:\=/%' && make -j4 2>&1"

if exist "%PROJECT_DIR%\release\attendance_system.exe" (
    echo ========================================
    echo BUILD SUCCESS!
    echo ========================================
) else (
    echo ========================================
    echo BUILD FAILED! Check errors above
    echo ========================================
)

endlocal
