@echo off
rem Runs mousiki_perf.ps1 without changing the PowerShell execution policy of the machine.
rem Any arguments are passed on, e.g.:  run_mousiki_perf.cmd -Terminal wt -Repeat 3
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0mousiki_perf.ps1" %*
echo.
pause
