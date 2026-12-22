@echo off
setlocal
cd /d "%~dp0"
if not defined SFML_ROOT set "SFML_ROOT=C:\SFML-2.6.1"
if not exist "%SFML_ROOT%\include\SFML\Graphics.hpp" (
  echo Set SFML_ROOT to your extracted SFML 2.6.1 folder. See README.md.
  goto failure
)
where g++ >nul 2>&1 || goto failure
if not exist build mkdir build
g++ -std=c++17 -O2 src\main.cpp -o build\NexusArcade.exe -I"%SFML_ROOT%\include" -L"%SFML_ROOT%\lib" -lsfml-graphics -lsfml-window -lsfml-audio -lsfml-system
if errorlevel 1 goto failure
set "PATH=%SFML_ROOT%\bin;%PATH%"
build\NexusArcade.exe
if errorlevel 1 goto failure
exit /b 0
:failure
echo Check that MinGW g++ is on PATH and matches the SFML package.
pause
exit /b 1
