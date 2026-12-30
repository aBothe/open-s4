/* GameStart.hpp - the start of the game, for WinMain (EntryPoint.cpp). Free functions: no class owns the process start. */
#ifndef S4R_GAMESTART_HPP
#define S4R_GAMESTART_HPP

/* the log file S4Rebuild.log next to the exe; first thing, before anything logs */
void S4R_OpenLog();

/* loads the system dbghelp.dll before anything can load the game folder's old one by name */
void S4R_PreloadSystemDbgHelp();

/* runs the game with the exe at gameExePath as its data and ends the process; returns only when that file is not V2.50.1516 */
int S4R_RunGame(const char *gameExePath);

#endif
