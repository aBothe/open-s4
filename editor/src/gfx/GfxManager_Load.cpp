/* GfxManager_Load.cpp - the steps of EnableGfxFile: the images (0x401810), the four index lists (0x401D60, 0x402060,
 * 0x402350, 0x402640), the palette (0x402900) and the palette offsets (0x402D50). The game's CGfxManager has the same
 * steps (main\src\resources\CGfxManager.cpp) on another layout. */
#include "gfx/GfxManager.hpp"

#include "Original.hpp"
#include "gfx/GfxLoadHelpers.hpp"
#include "io/CFileEx.hpp"
#include "msvc6_crt.h"
#include "thrown/CBBFileException.hpp"
#include "imports/GfxEngineImports.hpp"
#include "util/BoundedText.hpp"

using msvc6::MsvcString;

namespace editor {
namespace {

/* IGfxEngine::IsGuiMode and Use4444Palettes (GfxEngine.dll, stdcall, the engine object as the only argument), through
 * their IAT slots; the engine pointer is the global at 0x46CE60 */
using EngineQuery = bool(CC_STDCALL *)(void *engine);

bool EngineIsGuiMode()
{
    return ::editor::imports::gfxengine::IsGuiMode()(OriginalGlobal<void *>(0x46CE60));
}

bool EngineUses4444Palettes()
{
    return ::editor::imports::gfxengine::Use4444Palettes()(OriginalGlobal<void *>(0x46CE60));
}

/* turns the file offsets of an index list into pointers into `base`; an offset 0 means the first entry. The count comes
 * from the file size as (size - 0x14) >> 2 and is compared signed. */
void RelocateEntries(uint32_t *list, uint32_t count, const void *base)
{
    for (int32_t index = 0; index < static_cast<int32_t>(count); ++index) {
        const uint32_t offset = list[5 + index];
        list[5 + index] = (offset != 0 ? offset : 0x14) + reinterpret_cast<uint32_t>(base);
    }
}

} // namespace

/* <path>\<file>.<extension> read as a whole, the common start of 0x401D60 to 0x402640 and 0x402D50 */
uint32_t *GfxManager::LoadNumberedFile(const char *format, int file, int version, uint32_t *size)
{
    char path[260];
    util::FormatText(path, format, pathPrefix.CStr(), file);
    MsvcString name;
    name.Init(path);
    uint32_t *const data = reinterpret_cast<uint32_t *>(LoadFile(PassedCopy(name), size, version));
    ReleaseString(name);
    return data;
}

/* 0x401810 (thiscall, three stack arguments: file, mapped (low byte; 1 = map), version; ret 0xC; returns al) */
bool GfxManager::LoadGfx(int file, int mapped, int version)
{
    const uint8_t mappedByte = static_cast<uint8_t>(mapped);
    const char *format = "%s\\%d.gfx";
    if (file == 2) { /* the landscape textures */
        if (landscapeHigh != 0)
            format = flagBf4 != 0 ? "%s\\%d.gh6" : "%s\\%d.gh5";
        else
            format = flagBf4 != 0 ? "%s\\%d.gl6" : "%s\\%d.gl5";
    }
    char path[260];
    util::FormatText(path, format, pathPrefix.CStr(), file);
    MsvcString name;
    name.Init(path);

    /* volatile: the unmapped path reads the size through a null file object, as the original does */
    io::CFileEx *volatile fileObject = nullptr;
    if (mappedByte == 1) {
        fileObject = MapFile(PassedCopy(name), version);
        /* bug of the original kept: when the file cannot be opened, a still loaded file is taken as success and the size
         * is read through null */
        if (fileObject != nullptr)
            images[file].data = fileObject->GetData();
    } else {
        /* bug of the original kept (never reached: every caller maps the images): see above */
        images[file].data = LoadFile(PassedCopy(name), nullptr, version);
    }
    if (images[file].data == nullptr) {
        ReleaseString(name);
        return false;
    }
    images[file].mapped = mappedByte;
    images[file].file = fileObject;
    images[file].size = static_cast<uint32_t>(fileObject->GetSize());
    ReleaseString(name);
    return true;
}

/* 0x401D60 (thiscall, two stack arguments: file, version; ret 8; returns al) */
bool GfxManager::LoadGil(int file, int version)
{
    uint32_t size = 0;
    uint32_t *const data = LoadNumberedFile("%s\\%d.gil", file, version, &size);
    gil[file].data = data;
    if (data == nullptr)
        return false;
    gil[file].count = (size - 0x14) >> 2;
    RelocateEntries(data, gil[file].count, images[file].data);
    return true;
}

/* 0x402060 (thiscall, two stack arguments: file, version; ret 8; returns al) */
bool GfxManager::LoadDil(int file, int version)
{
    uint32_t size = 0;
    uint32_t *const data = LoadNumberedFile("%s\\%d.dil", file, version, &size);
    dil[file].data = data;
    if (data == nullptr)
        return false;
    dil[file].count = (size - 0x14) >> 2;
    RelocateEntries(data, dil[file].count, gil[file].data);
    return true;
}

/* 0x402350 (thiscall, two stack arguments: file, version; ret 8; returns al) */
bool GfxManager::LoadJil(int file, int version)
{
    uint32_t size = 0;
    uint32_t *const data = LoadNumberedFile("%s\\%d.jil", file, version, &size);
    jil[file].data = data;
    if (data == nullptr)
        return false;
    jil[file].count = (size - 0x14) >> 2;
    RelocateEntries(data, jil[file].count, dil[file].data);
    return true;
}

/* 0x402640 (thiscall, two stack arguments: file, version; ret 8; returns al): the entries stay file offsets */
bool GfxManager::LoadSil(int file, int version)
{
    uint32_t size = 0;
    uint32_t *const data = LoadNumberedFile("%s\\%d.sil", file, version, &size);
    sil[file].data = data;
    if (data == nullptr)
        return false;
    sil[file].count = (size - 0x14) >> 2;
    return true;
}

/* the palette file `name` mapped into palettes[file], inlined twice in 0x402900 */
void GfxManager::MapPalette(const MsvcString &name, int file, int version)
{
    io::CFileEx *const fileObject = MapFile(PassedCopy(name), version);
    if (fileObject != nullptr) {
        palettes[file].data = fileObject->GetData();
        palettes[file].file = fileObject;
        palettes[file].size = static_cast<uint32_t>(fileObject->GetSize());
    }
}

/* 0x402900 (thiscall, three stack arguments: file, version, gui (low byte); ret 0xC; returns al = 1): the 4444 RGBA palette
 * when GfxEngine uses those (not for file 1 in GUI mode), else or when it is missing the 565 / 555 one */
bool GfxManager::LoadPalette(int file, int version, uint8_t gui)
{
    char path[260];
    MsvcString name;
    name.InitEmpty();
    if ((!EngineIsGuiMode() || file != 1) && EngineUses4444Palettes()) {
        try {
            util::FormatText(path, "%s\\%d.p24", pathPrefix.CStr(), file);
            MsvcString built;
            built.Init(path);
            name.Assign(built);
            built.Free();
            MapPalette(name, file, version);
        } catch (::CBBFileException &) {
        }
        if (palettes[file].data != nullptr) {
            ReleaseString(name);
            return true;
        }
        GfxTrace("WARNING: 4444 RGBA file %s not found!*****************", path);
    }
    const char *format;
    if (flagBf4 != 0)
        format = gui != 0 ? "%s\\%d.pa6" : "%s\\%d.p26";
    else
        format = gui != 0 ? "%s\\%d.pa5" : "%s\\%d.p25";
    util::FormatText(path, format, pathPrefix.CStr(), file);
    MsvcString built;
    built.Init(path);
    name.Assign(built);
    built.Free();
    MapPalette(name, file, version);
    ReleaseString(name);
    /* quirk of the original kept: a missing palette is not an error */
    return true;
}

/* 0x402D50 (thiscall, three stack arguments: file, version, gui (low byte); ret 0xC; returns al): the palette offset of
 * each image, made pointers into the palette */
bool GfxManager::LoadPaletteIndex(int file, int version, uint8_t gui)
{
    uint32_t size = 0;
    uint32_t *const data = LoadNumberedFile(gui != 0 ? "%s\\%d.pil" : "%s\\%d.pi2", file, version, &size);
    paletteIndex[file] = data;
    if (data == nullptr)
        return false;
    RelocateEntries(data, (size - 0x14) >> 2, palettes[file].data);
    return true;
}

/* hook entry points */
bool CC_THISCALL S4R_GfxManager_LoadGfx(GfxManager *self, int file, int mapped, int version)
{
    return self->LoadGfx(file, mapped, version);
}

bool CC_THISCALL S4R_GfxManager_LoadGil(GfxManager *self, int file, int version) { return self->LoadGil(file, version); }

bool CC_THISCALL S4R_GfxManager_LoadDil(GfxManager *self, int file, int version) { return self->LoadDil(file, version); }

bool CC_THISCALL S4R_GfxManager_LoadJil(GfxManager *self, int file, int version) { return self->LoadJil(file, version); }

bool CC_THISCALL S4R_GfxManager_LoadSil(GfxManager *self, int file, int version) { return self->LoadSil(file, version); }

bool CC_THISCALL S4R_GfxManager_LoadPalette(GfxManager *self, int file, int version, int gui)
{
    return self->LoadPalette(file, version, static_cast<uint8_t>(gui));
}

bool CC_THISCALL S4R_GfxManager_LoadPaletteIndex(GfxManager *self, int file, int version, int gui)
{
    return self->LoadPaletteIndex(file, version, static_cast<uint8_t>(gui));
}

} // namespace editor
