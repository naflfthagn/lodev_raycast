@echo off
rem run_game.cmd - build (if needed) and launch the interactive viewer.
setlocal
cd /d "%~dp0"

where g++ >nul 2>nul
if errorlevel 1 (
  echo [ERROR] g++ was not found in PATH.
  pause
  exit /b 1
)

if not exist build mkdir build

echo Building game.exe...
g++ -std=c++17 -O2 -Wall -Wextra -Isrc src/game.cpp -o build/game.exe -lgdi32 -luser32
if errorlevel 1 (
  echo Build FAILED.
  pause
  exit /b 1
)

echo Starting... (W/S move, A/D strafe, mouse look, Space door, Esc quit)
start "" "%~dp0build\game.exe"
