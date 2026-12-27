@echo off
rem Starts the rebuilt game with the network log (S4Rebuild.log, lines that start with "net").
rem Copy next to S4Rebuild.exe. Use it on every PC of the multiplayer game.
set S4REBUILD=
set S4REBUILD_NETLOG=1
start "" /d "%~dp0." "%~dp0S4Rebuild.exe"
