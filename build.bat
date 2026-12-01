@echo off
title Easy Travel in C - Build Script
cd /d "%~dp0"

echo ========================================================================
echo       COMPILING EASY TRAVEL IN C (100%% PURE C11 TRANSIT SYSTEM)
echo ========================================================================
echo.
echo Compiling C Backend and Frontend modules with GCC...

gcc -std=c11 -Wall -Wextra -O2 -Ibackend -Ifrontend -Itest backend/storage.c backend/auth.c backend/crowd_engine.c backend/concession.c backend/travel_planner.c frontend/ui.c frontend/passenger_view.c frontend/driver_view.c frontend/conductor_view.c frontend/admin_view.c test/test_suite.c main.c -o easy_travel.exe -lm

if %ERRORLEVEL% EQU 0 (
    echo.
    echo ========================================================================
    echo  [BUILD SUCCESSFUL] Executable generated: easy_travel.exe
    echo ========================================================================
    echo.
    echo Running automated test suite verification:
    easy_travel.exe --test
) else (
    echo.
    echo [BUILD FAILED] Compilation errors encountered. Please check GCC setup.
)

pause
