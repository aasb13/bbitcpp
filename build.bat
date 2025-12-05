@echo off
echo Building Siroware for Windows...

REM Check if meson is installed
where meson >nul 2>nul
if %ERRORLEVEL% NEQ 0 (
    echo Error: Meson is not installed or not in PATH
    echo Please install meson: pip install meson
    pause
    exit /b 1
)

REM Check if ninja is installed
where ninja >nul 2>nul
if %ERRORLEVEL% NEQ 0 (
    echo Error: Ninja is not installed or not in PATH
    echo Please install ninja or use another backend
    pause
    exit /b 1
)

REM Clean previous build if exists
if exist build\ (
    echo Cleaning previous build...
    rmdir /s /q build
)

REM Create build directory
mkdir build

REM Configure with meson
echo Configuring with Meson...
meson setup build --backend=ninja

if %ERRORLEVEL% NEQ 0 (
    echo Error: Meson configuration failed
    pause
    exit /b 1
)

REM Build the project
echo Building project...
cd build
ninja

if %ERRORLEVEL% NEQ 0 (
    echo Error: Build failed
    cd ..
    pause
    exit /b 1
)

cd ..

echo.
echo ========================================
echo Build successful!
echo Executable: build\siroware.exe
echo ========================================
echo.
pause
