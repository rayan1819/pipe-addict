@echo off
cd /d "%~dp0"
if exist "bin\PipeAddict.exe" (
    start "" "bin\PipeAddict.exe"
) else (
    powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0build.ps1" -Run
)
