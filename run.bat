@echo off
setlocal
set PROJECT_DIR=%~dp0
set PATH=%PROJECT_DIR%msys2\mingw64\bin;%PATH%
start "" "%PROJECT_DIR%release\attendance_system.exe"
endlocal
