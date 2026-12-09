@echo off
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0scripts\setup-server.ps1" -BundleRoot "%~dp0." -Interactive
if errorlevel 1 pause
