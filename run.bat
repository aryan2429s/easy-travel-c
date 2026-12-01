@echo off
title Easy Travel in C - Smart Bus Transit System
cd /d "%~dp0"

if not exist easy_travel.exe (
    echo easy_travel.exe not found. Compiling now...
    call build.bat
)

if exist easy_travel.exe (
    easy_travel.exe
) else (
    echo Failed to start Easy Travel in C.
    pause
)
