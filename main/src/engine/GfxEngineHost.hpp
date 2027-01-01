/* GfxEngineHost.hpp - what the shared graphics engine (common/engine/gfxengine) takes from the program it is part of. This is
 * the game's side; the map editor's is editor/src/engine/GfxEngineHost.hpp. */
#pragma once

#include "msvc6.h"
#include "game/cheats/PlayerManacoptersFlag.hpp"
#include "util/BoundedText.hpp"

namespace engine {

/* the minimap is part of the one window */
constexpr bool kMiniMapHasOwnWindow = false;

/* the file with the engine's cursors and bitmaps: GfxEngine.dll next to S4Rebuild.exe */
inline bool GfxResourceFilePath(char (&path)[MAX_PATH])
{
    static const char kFileName[] = "GfxEngine.dll";
    HMODULE self = nullptr;
    DWORD length = 0;
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCSTR>(&GfxResourceFilePath), &self))
        length = GetModuleFileNameA(self, path, MAX_PATH);
    while (length > 0 && path[length - 1] != '\\')
        length--;
    if (length == 0 || length + sizeof(kFileName) > MAX_PATH)
        return false;
    util::CopyText(path + length, kFileName, MAX_PATH - length);
    return true;
}

} // namespace engine
