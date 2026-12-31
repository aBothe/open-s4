/* EditorEngineSupport.hpp - replaces the game's s4.h (the address map of S4_Main.exe) in the copied gfxengine sources.
 * It declares only what the copied engine code uses from that map; each name is listed where it is needed. */
#pragma once

#include <stddef.h>
#include <stdint.h>
#include <windows.h>

#include "msvc6.h"

/* the trace line of the program (defined by the editor's standalone exe and by its DLL) */
void S4R_Log(const char *format, ...);
