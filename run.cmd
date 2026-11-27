@echo off
rem run.cmd - build, test and render the demo with one double-click (ASCII only).
setlocal
cd /d "%~dp0"

where g++ >nul 2>nul
if errorlevel 1 (
  echo [ERROR] g++ was not found in PATH.
  echo         Install MSYS2/mingw-w64, or add its bin folder to PATH.
  pause
  exit /b 1
)

if not exist build mkdir build
if not exist out   mkdir out

echo [1/4] compiling engine...
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Isrc src/main.cpp -o build/raycast.exe
if errorlevel 1 ( echo   build FAILED & pause & exit /b 1 )

echo [2/4] compiling tests...
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Isrc tests/golden.cpp -o build/golden.exe
if errorlevel 1 ( echo   test build FAILED & pause & exit /b 1 )

echo [3/4] running golden tests...
build\golden.exe
if errorlevel 1 ( echo   TESTS FAILED & pause & exit /b 1 )

echo [4/4] rendering a fresh frame...
build\raycast.exe --scene scenes\demo.scene --out out\shot.ppm --pos 9.5,15.4 --yaw -90 --minimap
if errorlevel 1 ( echo   render FAILED & pause & exit /b 1 )

where python >nul 2>nul
if errorlevel 1 (
  echo [WARN] python not found: leaving out\shot.ppm ^(PPM, not PNG^).
) else (
  python tools\ppm2png.py out\shot.ppm out\shot.png
)

echo.
echo Done. Opening the output folder...
start "" explorer.exe "%~dp0out"
echo Press any key to close.
pause >nul

