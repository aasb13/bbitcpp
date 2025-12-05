@echo off
echo Cleaning build directory...

if exist build\ (
    echo Removing build directory...
    rmdir /s /q build
    echo Build directory removed.
) else (
    echo Build directory does not exist.
)

REM Clean any other generated files
if exist meson-info\ (
    rmdir /s /q meson-info
)
if exist meson-logs\ (
    rmdir /s /q meson-logs
)
if exist meson-private\ (
    rmdir /s /q meson-private
)

echo Cleanup complete.
pause
