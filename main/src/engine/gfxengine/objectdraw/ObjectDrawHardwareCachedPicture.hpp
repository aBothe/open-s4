/*
 * ObjectDrawHardwareCachedPicture.hpp - the helper 0x18C0BCB0 of the hardware object draws of GfxEngine.dll (the callers
 * are 0x18C08C50, 0x18C09F30, 0x18C0A3E0, 0x18C09230, 0x18C0A2C0, 0x18C0AB30 and 0x18C09110). The name is a GUESS: the
 * helper places one picture in the texture cache (AddEntry, LockSurface4, the decode, UnlockSurface4, SetPair and an
 * Append of the record table), or hands the picture to the software-style draw 0x18C0AC40 when no cache entry fits.
 * See ObjectDrawHardwareCachedPicture.cpp for the branches.
 */
#ifndef S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWHARDWARECACHEDPICTURE_HPP
#define S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWHARDWARECACHEDPICTURE_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::gfxengine::objectdraw {

class ObjectDrawHardwareCachedPicture {
public:
    /* 0x18C0BCB0 (cdecl, 12 dword arguments, caller cleans, result in al: 1, or 0 when the size limit is exceeded).
     * Argument names are GUESSES from the callers; offsetXBits and offsetYBits are float bits (passed through, never converted).
     * recordFlag is 0 in every caller. */
    static uint8_t CC_CDECL Run(uint32_t colourRow, uint32_t stream, uint32_t objectId, uint32_t objectKind,
                                uint32_t widthRaw, uint32_t heightRaw, uint32_t offsetXBits, uint32_t offsetYBits,
                                uint32_t recordFlag, uint32_t recordKey, uint32_t entryFlag, uint32_t drawFlags);

    /* the run-length decode of the listing's pixel loop (inside 0x18C0BCB0, between the pushal and popal):
     * writes the picture rows of `in` into the locked texture at `dst`, `w` pixels per row, `pitch` bytes per row */
    static void DecodeRows(const uint16_t *row, const uint8_t *in, uint32_t dst, int32_t w, int32_t pitch);
};

} /* namespace engine::gfxengine::objectdraw */

#endif
