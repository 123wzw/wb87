@echo off
chcp 65001 >nul
echo ============================================
echo  GLAD OpenGL Loader Generator
echo ============================================
echo.

where python >nul 2>&1
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Python not found. Please install Python 3.x
    echo Download from: https://www.python.org/downloads/
    pause
    exit /b 1
)

echo [1/3] Installing glad Python package...
python -m pip install --quiet glad2

if not exist "deps\glad\include" mkdir "deps\glad\include"
if not exist "deps\glad\src" mkdir "deps\glad\src"

echo [2/3] Generating GLAD for OpenGL 3.3 Core...
python -m glad --api="gl:core=3.3" --generator="c" --out-path="deps\glad" --reproducible

if %ERRORLEVEL% EQU 0 (
    echo.
    echo [SUCCESS] GLAD files generated in deps\glad\
    echo   Include: deps\glad\include\
    echo   Source:  deps\glad\src\glad.c
) else (
    echo.
    echo [ERROR] GLAD generation failed.
    echo Alternative: visit https://glad.dav1d.de/
    echo   Language: C/C++
    echo   Specification: OpenGL
    echo   API: gl=3.3 (Core)
    echo   Options: Generate a loader
    echo Then extract to deps\glad\
)

echo.
pause
