/*
 * ObjectDrawHardwareBlitGlobals.hpp - the GfxEngine.dll globals of the hardware object draw helper 0x18C0B5C0
 * (ObjectDrawHardwareBlit). The addresses are in the comments. The names are GUESSES from their use in the listing.
 * The helper stores these; the blit passes of ObjectDrawHardwareBlit.cpp keep the same values in locals, and the
 * stores are kept because other draws may read them.
 */
#ifndef S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWHARDWAREBLITGLOBALS_HPP
#define S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWHARDWAREBLITGLOBALS_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::gfxengine::objectdraw {

struct ObjectDrawHardwareBlitGlobals {
    /* 0x18C40EB4: outX of the last AddEntry (written through its outX pointer) */
    static uint32_t &EntryX() { return GAME_VAR(uint32_t, 0x18C40EB4); }
    /* 0x18C40E64: outY of the last AddEntry (written through its outY pointer) */
    static uint32_t &EntryY() { return GAME_VAR(uint32_t, 0x18C40E64); }
    /* 0x18C60EDC: index of the entry the draw uses (keyCount - 1 of the cache manager); read as a byte by Append */
    static int32_t &EntryIndex() { return GAME_VAR(int32_t, 0x18C60EDC); }

    /* flag set path (0x18C0B778 blitter with zero and 0x7000 fills) */
    /* 0x18C40E4C: the 256-pixel source row (words) the blitter reads colours from */
    static uint16_t *&SourceRow() { return GAME_VAR(uint16_t *, 0x18C40E4C); }
    /* 0x18C60F08: the record stream */
    static const uint8_t *&Stream() { return GAME_VAR(const uint8_t *, 0x18C60F08); }
    /* 0x18C40E84: the first pixel of the entry (locked surface + offsets) */
    static uint16_t *&Dst() { return GAME_VAR(uint16_t *, 0x18C40E84); }
    /* 0x18C40EA0: bytes per surface row (the pitch of the locked surface) */
    static int32_t &Pitch() { return GAME_VAR(int32_t, 0x18C40EA0); }
    /* 0x18C40E40: source columns per row (the body width) */
    static int32_t &Columns() { return GAME_VAR(int32_t, 0x18C40E40); }
    /* 0x18C40E8C: the body height argument (stored, not read by the blit) */
    static int32_t &BodyHeight() { return GAME_VAR(int32_t, 0x18C40E8C); }
    /* 0x18C40EB8: *ObjectDrawGlobals::Step() as read by the flag set path (stored, not read by the blit) */
    static int32_t &StepValue() { return GAME_VAR(int32_t, 0x18C40EB8); }

    /* flag clear path (0x18C0BBD9 blitter with the shade of the existing pixels) */
    /* 0x18C60EF8: bytes per surface row */
    static int32_t &ShadePitch() { return GAME_VAR(int32_t, 0x18C60EF8); }
    /* 0x18C40E78: the body height argument (stored, not read by the blit) */
    static int32_t &ShadeBodyHeight() { return GAME_VAR(int32_t, 0x18C40E78); }
    /* 0x18C65D54: the record stream */
    static const uint8_t *&ShadeStream() { return GAME_VAR(const uint8_t *, 0x18C65D54); }
    /* 0x18C40ED0: the 256-pixel source row */
    static uint16_t *&ShadeSourceRow() { return GAME_VAR(uint16_t *, 0x18C40ED0); }
    /* 0x18C40EBC: the first pixel of the shaded draw */
    static uint16_t *&ShadeDst() { return GAME_VAR(uint16_t *, 0x18C40EBC); }
    /* 0x18C40E80: source columns per row of the shaded draw */
    static int32_t &ShadeColumns() { return GAME_VAR(int32_t, 0x18C40E80); }
    /* 0x18C60F14: *ObjectDrawGlobals::Step() as read by the flag clear path (stored, not read by the blit) */
    static int32_t &ShadeStepValue() { return GAME_VAR(int32_t, 0x18C60F14); }
};

} /* namespace engine::gfxengine::objectdraw */

#endif
