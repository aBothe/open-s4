/*
 * GfxResources.cpp - the resources of GfxEngine.dll, read from the file (see GfxResources.hpp).
 */
#include "s4.h"
#include "engine/gfxengine/GfxResources.hpp"
#include "engine/gfxengine/PeResourceFile.hpp"

namespace engine::gfxengine {

namespace {

constexpr uint16_t kTypeCursor = 1, kTypeBitmap = 2, kTypeGroupCursor = 12; /* RT_CURSOR, RT_BITMAP, RT_GROUP_CURSOR */
constexpr DWORD kResourceVersion = 0x00030000; /* the format version CreateIconFromResourceEx expects */

} /* namespace */

const uint16_t GfxResources::kCursorIds[GfxResources::kCursorCount] = {
    101, 102, 109, 110, 111, 112, 113, 114, 119, 120, 121, 122, 123, 124, 125, 126, 127, 128,
    129, 130, 131, 132, 133, 134, 135, 136, 137, 139, 140, 141, 142, 143, 144, 145, 146, 147,
};

const PeResourceFile *GfxResources::File()
{
    static PeResourceFile file;
    static bool opened = false;
    if (opened)
        return &file;

    static const char kFileName[] = "GfxEngine.dll";
    HMODULE self = nullptr;
    char path[MAX_PATH];
    DWORD length = 0;
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCSTR>(&GfxResources::File), &self))
        length = GetModuleFileNameA(self, path, MAX_PATH);
    while (length > 0 && path[length - 1] != '\\')
        length--;
    if (length == 0 || length + sizeof(kFileName) > MAX_PATH) {
        S4R_Log("GfxEngine resources: the folder of S4Rebuild.exe is unknown");
        return nullptr;
    }
    lstrcpyA(path + length, kFileName);
    opened = file.Open(path);
    if (!opened) {
        S4R_Log("GfxEngine resources: cannot read %s (error %lu)", path, GetLastError());
        return nullptr;
    }
    S4R_Log("GfxEngine resources: %s read", path);
    return &file;
}

HCURSOR GfxResources::CreateCursorFromFile(uint16_t id)
{
    const PeResourceFile *file = File();
    uint32_t size = 0;
    const uint8_t *group = file != nullptr ? file->Find(kTypeGroupCursor, id, size) : nullptr;
    if (group == nullptr)
        return nullptr;
    /* the image of the group that LoadCursorA would choose: the system's cursor size */
    const int image = LookupIconIdFromDirectoryEx(const_cast<BYTE *>(group), FALSE, 0, 0, LR_DEFAULTSIZE);
    const uint8_t *bits = image != 0 ? file->Find(kTypeCursor, static_cast<uint16_t>(image), size) : nullptr;
    if (bits == nullptr)
        return nullptr;
    return reinterpret_cast<HCURSOR>(CreateIconFromResourceEx(const_cast<BYTE *>(bits), size, FALSE, kResourceVersion, 0, 0,
                                                              LR_DEFAULTSIZE));
}

HCURSOR GfxResources::Cursor(uint16_t id)
{
    /* LoadCursorA returned one shared handle per resource; the engine asks again for every new device */
    static HCURSOR cursors[kCursorCount];
    for (int i = 0; i < kCursorCount; i++) {
        if (kCursorIds[i] != id)
            continue;
        if (cursors[i] == nullptr)
            cursors[i] = CreateCursorFromFile(id);
        return cursors[i];
    }
    return nullptr;
}

HBITMAP GfxResources::Bitmap(uint16_t id)
{
    const PeResourceFile *file = File();
    uint32_t size = 0;
    const uint8_t *data = file != nullptr ? file->Find(kTypeBitmap, id, size) : nullptr;
    if (data == nullptr)
        return nullptr;
    /* a bitmap resource is a packed DIB: the header, the colour table, the pixels */
    const auto *info = reinterpret_cast<const BITMAPINFO *>(data);
    const BITMAPINFOHEADER &header = info->bmiHeader;
    uint32_t colors = header.biClrUsed;
    if (colors == 0 && header.biBitCount <= 8)
        colors = 1u << header.biBitCount;
    const uint8_t *pixels = data + header.biSize + colors * sizeof(RGBQUAD);
    const HDC screen = GetDC(nullptr);
    const HBITMAP bitmap = CreateDIBitmap(screen, &header, CBM_INIT, pixels, info, DIB_RGB_COLORS);
    ReleaseDC(nullptr, screen);
    return bitmap;
}

} // namespace engine::gfxengine
