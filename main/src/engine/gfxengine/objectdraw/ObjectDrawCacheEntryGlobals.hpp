/*
 * ObjectDrawCacheEntryGlobals.hpp - the GfxEngine.dll globals of the hardware object draw 0x18C0AC40
 * (ObjectDrawCacheEntry). The addresses are in the comments. The names are GUESSES from their use in the listing.
 * The draw stores these in the order of the listing (other draws may read them), and the passes of
 * ObjectDrawCacheEntry.cpp read them back where the listing does.
 */
#ifndef S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWCACHEENTRYGLOBALS_HPP
#define S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWCACHEENTRYGLOBALS_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::gfxengine::objectdraw {

struct ObjectDrawCacheEntryGlobals {
    /* addresses below are the GfxEngine.dll globals; "picture" is the scaled pass (flag 0x40 and the size limit) */

    /* 0x18C40E50: the first pixel of the picture pass (the locked cache surface plus the entry offsets) */
    static uint32_t &PictureDst() { return GAME_VAR(uint32_t, 0x18C40E50); }
    /* 0x18C40EC4: the 256-pixel source row of the picture pass (its colours index it) */
    static uint32_t &PictureRow() { return GAME_VAR(uint32_t, 0x18C40EC4); }
    /* 0x18C40E6C: bytes per row of the locked cache surface (the picture pass) */
    static uint32_t &PicturePitch() { return GAME_VAR(uint32_t, 0x18C40E6C); }
    /* 0x18C40E5C: the record stream of the picture pass */
    static uint32_t &PictureStream() { return GAME_VAR(uint32_t, 0x18C40E5C); }
    /* 0x18C60EF0: source columns of the record (the picture pass; a copy of the argument) */
    static int32_t &PictureCols() { return GAME_VAR(int32_t, 0x18C60EF0); }
    /* 0x18C40E44: the rows argument of the picture pass (a copy of the argument) */
    static int32_t &PictureRows() { return GAME_VAR(int32_t, 0x18C40E44); }
    /* 0x18C40E74: the entry width in pixels, Sizes[cols] */
    static int32_t &PictureWidth() { return GAME_VAR(int32_t, 0x18C40E74); }
    /* 0x18C40E88: the entry height in pixels, Sizes[rows] */
    static int32_t &PictureHeight() { return GAME_VAR(int32_t, 0x18C40E88); }
    /* 0x18C60EE4: pixels the first row is moved by (zero here; added twice to the destination) */
    static int32_t &ColumnOffset() { return GAME_VAR(int32_t, 0x18C60EE4); }
    /* 0x18C40E48: the output row of the picture pass */
    static int32_t &Row() { return GAME_VAR(int32_t, 0x18C40E48); }
    /* 0x18C60F10: the destination pixel of the current row of the picture pass */
    static uint32_t &Dst() { return GAME_VAR(uint32_t, 0x18C60F10); }
    /* 0x18C65D48: the stream position of the picture pass */
    static uint32_t &Stream() { return GAME_VAR(uint32_t, 0x18C65D48); }
    /* 0x18C60F0C: the pixels the current row moves by (Advance of the picture pass) */
    static uint32_t &RowPixels() { return GAME_VAR(uint32_t, 0x18C60F0C); }
    /* 0x18C40E98: the columns left in the row, saved at the row start */
    static int32_t &SavedCols() { return GAME_VAR(int32_t, 0x18C40E98); }
    /* 0x18C60EF4: the accumulator of the picture pass (16.16) */
    static int32_t &Acc() { return GAME_VAR(int32_t, 0x18C60EF4); }
    /* 0x18C40EAC: the accumulator saved at the row start */
    static int32_t &SavedAcc() { return GAME_VAR(int32_t, 0x18C40EAC); }
    /* 0x18C60F00: the 16.16 step of the picture pass (a copy of *ObjectDrawGlobals::Step()) */
    static int32_t &StepCopy() { return GAME_VAR(int32_t, 0x18C60F00); }

    /* 0x18C40E84: the first pixel of the raw pass (the locked cache surface plus the entry offsets) */
    static uint32_t &RawDst() { return GAME_VAR(uint32_t, 0x18C40E84); }
    /* 0x18C40E4C: the 256-pixel source row of the raw pass */
    static uint32_t &RawRow() { return GAME_VAR(uint32_t, 0x18C40E4C); }
    /* 0x18C60F08: the record stream of the raw pass */
    static uint32_t &RawStream() { return GAME_VAR(uint32_t, 0x18C60F08); }
    /* 0x18C40EA0: bytes per row of the locked cache surface (the raw pass) */
    static int32_t &RawPitch() { return GAME_VAR(int32_t, 0x18C40EA0); }
    /* 0x18C40E40: source columns per row (the raw pass; a copy of the argument) */
    static int32_t &RawCols() { return GAME_VAR(int32_t, 0x18C40E40); }
    /* 0x18C40E8C: the rows argument (stored, not read by the raw pass) */
    static int32_t &RawRows() { return GAME_VAR(int32_t, 0x18C40E8C); }
    /* 0x18C40EB8: *ObjectDrawGlobals::Step() as the raw pass reads it (stored, not read by the pass) */
    static int32_t &RawStep() { return GAME_VAR(int32_t, 0x18C40EB8); }
};

} /* namespace engine::gfxengine::objectdraw */

#endif
