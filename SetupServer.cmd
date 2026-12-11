@echo off
setlocal
rem Windows PowerShell must not inherit PowerShell 7's incompatible module paths.
set "PSModulePath="
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -ExecutionPolicy Bypass -File "%~dp0scripts\setup-server.ps1" -BundleRoot "%~dp0." -Interactive %*
set "TacticalSetupExitCode=%ERRORLEVEL%"
if not "%TacticalSetupExitCode%"=="0" echo Setup failed. Read the error above before retrying.
pause
endlocal & exit /b %TacticalSetupExitCode%
