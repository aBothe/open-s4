/* GfxManager.hpp - the editor's graphics manager (S4Editor.exe, GfxManager.cpp: the trace text "GfxManager.cpp: Enabling
 * GfxFile %d" at 0x45690C). Its layout differs from the game's resources::CGfxManager (40 files, other order), so it is its
 * own class. Object size 0xC10.
 * Rewrite boundary: Init, EnableGfxFile, the load steps and the two file functions are rebuilt. The constructor, destructor
 * and DisableGfxFile are in src\startup; the message box (0x403950) and the string helper 0x401280 stay original. */
#pragma once

#include <stddef.h>
#include <stdint.h>

#include "msvc6.h"
#include "gfx/GfxIndexList.hpp"
#include "gfx/GfxMappedFile.hpp"

namespace editor {

class GfxManager {
public:
    /* 0x4014E0 (thiscall, no stack arguments; ret; returns al = 1 on every path): enables the files the editor loads
     * at start-up. */
    bool Init();

    /* 0x401660 (thiscall, four stack arguments: file, type, mapped, version; ret 0x10; returns al). Guessed meaning: the
     * type selects which of the original steps load the file (the switch of the listing has eleven entries, 0..10). */
    bool EnableGfxFile(int file, int type, int mapped, int version);

private:
    /* 0x401660 tail (not a function of its own in the listing, the shared end of cases 0..8): 0x402900 and 0x402D50 with flag 0 */
    bool FinishGfxFile(int file, int version);

public:
    /* the steps of EnableGfxFile (GfxManager_Load.cpp); conventions at the definitions */
    bool LoadGfx(int file, int mapped, int version);              /* 0x401810 */
    bool LoadGil(int file, int version);                          /* 0x401D60 */
    bool LoadDil(int file, int version);                          /* 0x402060 */
    bool LoadJil(int file, int version);                          /* 0x402350 */
    bool LoadSil(int file, int version);                          /* 0x402640 */
    bool LoadPalette(int file, int version, uint8_t gui);         /* 0x402900 */
    bool LoadPaletteIndex(int file, int version, uint8_t gui);    /* 0x402D50 */

    /* GfxManager_Files.cpp */
    uint8_t *LoadFile(msvc6::MsvcString name, uint32_t *size, int version); /* 0x403A80 */
    io::CFileEx *MapFile(msvc6::MsvcString name, int version);              /* 0x4042D0 */

private:
    uint32_t *LoadNumberedFile(const char *format, int file, int version, uint32_t *size);
    void MapPalette(const msvc6::MsvcString &name, int file, int version);
    void ShowFileError(const char *intro, const msvc6::MsvcString &name);

public: /* the layout, asserted below */
    static constexpr int kFileCount = 40;

    uint32_t reservedWord;                  /* +0x000: the original's vptr (0x4454E8 of S4Editor.exe). No code calls a slot of it or reads
                                             * it (see StartupGfxManagerObject.cpp), so the rebuild keeps the four bytes and writes 0. */
    GfxMappedFile palettes[kFileCount];     /* +0x004 */
    uint32_t *paletteIndex[kFileCount];     /* +0x284: .pil / .pi2, entries relative to the palette */
    GfxIndexList gil[kFileCount];           /* +0x324: -> pointers into images[n].data */
    GfxIndexList dil[kFileCount];           /* +0x464: -> pointers into gil[n].data */
    GfxIndexList jil[kFileCount];           /* +0x5A4: -> pointers into dil[n].data */
    GfxIndexList sil[kFileCount];           /* +0x6E4: offsets into jil[n].data */
    GfxMappedFile images[kFileCount];       /* +0x824 */
    uint8_t unknownAa4[0x140];              /* +0xAA4: the first 0xA0 bytes are cleared by the constructor */
    msvc6::MsvcString pathPrefix;           /* +0xBE4: "Gfx" */
    uint8_t flagBf4;          /* +0xBF4: 1: the .gh6 / .p26 / .pa6 files, else .gh5 / .p25 / .pa5 (the game's m_highColor);
                               * Init passes (flagBf4 == 0) to 0x404F10 */
    uint8_t landscapeHigh;    /* +0xBF5: 1: .gh5 / .gh6 landscape textures, else .gl5 / .gl6 */
    uint8_t unknownBf6[2];
    int32_t lastEnabledFile;  /* +0xBF8: set by EnableGfxFile for type 9 when it succeeds (guess: the file loaded last) */
    msvc6::MsvcString errorText;            /* +0xBFC: the text of the last error message box */
    uint8_t flagC0C;          /* +0xC0C: read by Init and EnableGfxFile (guess: a second palette option) */
};

static_assert(offsetof(GfxManager, palettes) == 0x004, "editor::GfxManager::palettes");
static_assert(offsetof(GfxManager, paletteIndex) == 0x284, "editor::GfxManager::paletteIndex");
static_assert(offsetof(GfxManager, gil) == 0x324, "editor::GfxManager::gil");
static_assert(offsetof(GfxManager, sil) == 0x6E4, "editor::GfxManager::sil");
static_assert(offsetof(GfxManager, images) == 0x824, "editor::GfxManager::images");
static_assert(offsetof(GfxManager, pathPrefix) == 0xBE4, "editor::GfxManager::pathPrefix");
static_assert(offsetof(GfxManager, errorText) == 0xBFC, "editor::GfxManager::errorText");
static_assert(offsetof(GfxManager, flagBf4) == 0xBF4, "editor::GfxManager::flagBf4");
static_assert(offsetof(GfxManager, lastEnabledFile) == 0xBF8, "editor::GfxManager::lastEnabledFile");
static_assert(offsetof(GfxManager, flagC0C) == 0xC0C, "editor::GfxManager::flagC0C");

} // namespace editor

/* hook entry points (editor\hooks\gfx.txt) */
namespace editor {
bool CC_THISCALL S4R_GfxManager_Init(GfxManager *self);                                   /* 0x4014E0 */
bool CC_THISCALL S4R_GfxManager_EnableGfxFile(GfxManager *self, int file, int type, int mapped, int version); /* 0x401660 */

/* the load chain (editor\hooks\startup.txt) */
bool CC_THISCALL S4R_GfxManager_LoadGfx(GfxManager *self, int file, int mapped, int version);       /* 0x401810 */
bool CC_THISCALL S4R_GfxManager_LoadGil(GfxManager *self, int file, int version);                   /* 0x401D60 */
bool CC_THISCALL S4R_GfxManager_LoadDil(GfxManager *self, int file, int version);                   /* 0x402060 */
bool CC_THISCALL S4R_GfxManager_LoadJil(GfxManager *self, int file, int version);                   /* 0x402350 */
bool CC_THISCALL S4R_GfxManager_LoadSil(GfxManager *self, int file, int version);                   /* 0x402640 */
bool CC_THISCALL S4R_GfxManager_LoadPalette(GfxManager *self, int file, int version, int gui);      /* 0x402900 */
bool CC_THISCALL S4R_GfxManager_LoadPaletteIndex(GfxManager *self, int file, int version, int gui); /* 0x402D50 */
uint8_t *CC_THISCALL S4R_GfxManager_LoadFile(GfxManager *self, msvc6::MsvcString name, uint32_t *size, int version); /* 0x403A80 */
io::CFileEx *CC_THISCALL S4R_GfxManager_MapFile(GfxManager *self, msvc6::MsvcString name, int version);              /* 0x4042D0 */
} // namespace editor
