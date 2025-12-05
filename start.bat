@echo off
echo Starting Siroware...

if not exist build\siroware.exe (
    echo Error: siroware.exe not found!
    echo Please run build.bat first
    pause
    exit /b 1
)

cd build
siroware.exe

if %ERRORLEVEL% NEQ 0 (
    echo.
    echo Program exited with error code %ERRORLEVEL%
    pause
)
