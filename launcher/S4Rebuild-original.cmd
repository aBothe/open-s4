@echo off
rem Control run: starts the game with S4REBUILD=0, so the original code runs (nothing is hooked, no network log).
rem Copy next to S4Rebuild.exe.
set S4REBUILD_NETLOG=
set S4REBUILD=0
start "" /d "%~dp0." "%~dp0S4Rebuild.exe"
