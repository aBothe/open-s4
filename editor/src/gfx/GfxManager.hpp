/* GfxManager.hpp - the editor's graphics manager (S4Editor.exe, GfxManager.cpp: the trace text "GfxManager.cpp: Enabling
 * GfxFile %d" at 0x45690C). Its layout differs from the game's resources::CGfxManager, so it is its own class. Only the
 * fields that the rebuilt functions touch are declared; the rest of the object (vtable 0x4454E8, the file tables and the
 * std::string members at 0xBE4 and 0xBFC) is not named yet and stays as bytes.
 * Rewrite boundary: Init and EnableGfxFile are rebuilt. EnableGfxFile calls the original steps at 0x401810, 0x401D60,
 * 0x402060, 0x402350, 0x402640, 0x402900 and 0x402D50 (each has an SEH frame; not ported). The constructor (0x401100),
 * the destructor (0x401390, it resets the vptr and the strings) and the string helpers 0x401280
 * and 0x401BC0 are not ported. */
#ifndef S4E_GFX_GFXMANAGER_HPP
#define S4E_GFX_GFXMANAGER_HPP

#include <stddef.h>
#include <stdint.h>

#include "msvc6.h"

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

public: /* the layout, asserted below */
    uint8_t unknownBeforeFlagBf4[0xBF4];
    uint8_t flagBf4;          /* +0xBF4: read by Init; Init passes (flagBf4 == 0) to 0x404F10 (guess: a palette option) */
    uint8_t unknownBf5[3];
    int32_t lastEnabledFile;  /* +0xBF8: set by EnableGfxFile for type 9 when it succeeds (guess: the file loaded last) */
    uint8_t unknownBfc[0x10]; /* +0xBFC: std::string member, not used here */
    uint8_t flagC0C;          /* +0xC0C: read by Init and EnableGfxFile (guess: a second palette option) */
};

static_assert(offsetof(GfxManager, flagBf4) == 0xBF4, "editor::GfxManager::flagBf4");
static_assert(offsetof(GfxManager, lastEnabledFile) == 0xBF8, "editor::GfxManager::lastEnabledFile");
static_assert(offsetof(GfxManager, flagC0C) == 0xC0C, "editor::GfxManager::flagC0C");

} // namespace editor

/* hook entry points (editor\hooks\gfx.txt) */
namespace editor {
bool CC_THISCALL S4R_GfxManager_Init(GfxManager *self);                                   /* 0x4014E0 */
bool CC_THISCALL S4R_GfxManager_EnableGfxFile(GfxManager *self, int file, int type, int mapped, int version); /* 0x401660 */
} // namespace editor

#endif
