/*
 * GfxResources.cpp - the resources of GfxEngine.dll, loaded from the file (see GfxResources.hpp).
 */
#include "s4.h"
#include "engine/gfxengine/GfxResources.hpp"

namespace engine::gfxengine {

const uint16_t GfxResources::kCursorIds[GfxResources::kCursorCount] = {
    101, 102, 109, 110, 111, 112, 113, 114, 119, 120, 121, 122, 123, 124, 125, 126, 127, 128,
    129, 130, 131, 132, 133, 134, 135, 136, 137, 139, 140, 141, 142, 143, 144, 145, 146, 147,
};

HMODULE GfxResources::Module()
{
    static HMODULE module = nullptr;
    if (module != nullptr)
        return module;

    static const char kFileName[] = "GfxEngine.dll";
    HMODULE self = nullptr;
    char path[MAX_PATH];
    DWORD length = 0;
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCSTR>(&GfxResources::Module), &self))
        length = GetModuleFileNameA(self, path, MAX_PATH);
    while (length > 0 && path[length - 1] != '\\')
        length--;
    if (length == 0 || length + sizeof(kFileName) > MAX_PATH) {
        S4R_Log("GfxEngine resources: the folder of S4Rebuild.dll is unknown");
        return nullptr;
    }
    lstrcpyA(path + length, kFileName);
    module = LoadLibraryExA(path, nullptr, LOAD_LIBRARY_AS_DATAFILE | LOAD_LIBRARY_AS_IMAGE_RESOURCE);
    if (module == nullptr)
        S4R_Log("GfxEngine resources: cannot open %s (error %lu)", path, GetLastError());
    else
        S4R_Log("GfxEngine resources: %s mapped at %p", path, module);
    return module;
}

HCURSOR GfxResources::Cursor(uint16_t id)
{
    const HMODULE module = Module();
    return module != nullptr ? LoadCursorA(module, MAKEINTRESOURCEA(id)) : nullptr;
}

HBITMAP GfxResources::Bitmap(uint16_t id)
{
    const HMODULE module = Module();
    return module != nullptr ? LoadBitmapA(module, MAKEINTRESOURCEA(id)) : nullptr;
}

} // namespace engine::gfxengine
