@echo off
setlocal
cd /d "%~dp0"
where cmake >nul 2>nul
if errorlevel 1 (
  echo Install CMake and Visual Studio 2022 with Desktop development with C++.
  echo See README.md for setup instructions.
  pause
  exit /b 1
)
cmake -S . -B build -A x64
if errorlevel 1 goto failed
cmake --build build --config Release --parallel
if errorlevel 1 goto failed
ctest --test-dir build -C Release --output-on-failure
if errorlevel 1 goto failed
start "" "build\Release\ScoopAndStudy.exe"
exit /b 0
:failed
echo Build did not finish. See the error above and README.md.
pause
exit /b 1
