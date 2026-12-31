/* GfxEngineHost.hpp - what the shared graphics engine (common/engine/gfxengine) takes from the program it is part of. This is
 * the map editor's side; the game's is main/src/engine/GfxEngineHost.hpp. */
#pragma once

#include <stddef.h>
#include <stdint.h>
#include <windows.h>

#include "msvc6.h"

/* the trace line of the program (defined by the editor's standalone exe and by its DLL) */
void S4R_Log(const char *format, ...);

/* the editor has no cheats */
#define S4R_PLAYER_MANACOPTERS 0

namespace engine {

/* the minimap is a window of its own (the game draws it into its one window) */
constexpr bool kMiniMapHasOwnWindow = true;

/* the file with the engine's cursors and bitmaps: the editor's own GfxEngine.dll (the current folder is the game folder) */
inline bool GfxResourceFilePath(char (&path)[MAX_PATH])
{
    const DWORD length = GetFullPathNameA("Editor\\GfxEngine.dll", MAX_PATH, path, nullptr);
    return length != 0 && length < MAX_PATH;
}

} // namespace engine
