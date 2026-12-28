/*
 * ObjectDrawGlobals.hpp - the GfxEngine.dll globals the software object draws read (the addresses are in the comments).
 * The names are GUESSES from their use in the draws.
 */
#ifndef S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWGLOBALS_HPP
#define S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWGLOBALS_HPP

#include "engine/gfxengine/GfxVariables.hpp"
#include "engine/gfxengine/GfxHardwareState.hpp"
#include "engine/gfxengine/GfxConstants.hpp"
#include <stdint.h>
#include "msvc6.h"

namespace engine::gfxengine::objectdraw {

struct ObjectDrawGlobals {
    /* 0x18C66540: pointer to the 256-pixel source row that the blitter scales */
    static uint16_t *&SourceRow() { return GAME_VAR(uint16_t *, (GFX_ADDR(S4R_objectRecords) + 0x674)); }
    /* 0x18C6646C[info]: pointer to the stream record of an object (12-byte header, then the RLE stream) */
    static const uint8_t *&Record(uint32_t info) { return GAME_VAR(const uint8_t *, (GFX_ADDR(S4R_objectRecords) + 0x5A0) + info * 4); }
    /* 0x18C664F8[info]: pointer to the 256-pixel source row of an object (the sixth draw takes it per info, not the global row) */
    static uint16_t *&SourceRowOf(uint32_t info) { return GAME_VAR(uint16_t *, (GFX_ADDR(S4R_objectRecords) + 0x62C) + info * 4); }
    /* 0x18C65ECC[recordSlot + 20 * info]: pointer to the stream record of the sixth draw (index in dwords) */
    static const uint8_t *&RecordOf(uint32_t recordSlot, uint32_t info) { return GAME_VAR(const uint8_t *, GFX_ADDR(S4R_objectRecords) + (recordSlot + 20u * info) * 4); }
    /* 0x18C39060: float factor that turns the header offsets into pixels */
    static float &OffsetScale() { return GAME_VAR(float, (GFX_ADDR(S4R_viewState) + 0x70)); }
    /* 0x18C39028: left edge of the clip rectangle */
    static int32_t &ClipLeft() { return GAME_VAR(int32_t, (GFX_ADDR(S4R_viewState) + 0x38)); }
    /* 0x18C38FD8: right edge of the clip rectangle */
    static int32_t &ClipRight() { return GAME_VAR(int32_t, (GFX_ADDR(S4R_renderConfig) + 0x10)); }
    /* 0x18C38FDC: bottom edge of the clip rectangle */
    static int32_t &ClipBottom() { return GAME_VAR(int32_t, (GFX_ADDR(S4R_renderConfig) + 0x14)); }
    /* 0x18C76738: pointer to the table of sizes that the header words index */
    static int32_t *&Sizes() { return GAME_VAR(int32_t *, (GFX_ADDR(S4R_surfaceState) + 0x1C)); }
    /* 0x18C76318: pointer to the 16.16 step (source columns to output pixels) */
    static int32_t *&Step() { return GAME_VAR(int32_t *, (GFX_ADDR(S4R_drawState) + 0x14)); }
    /* 0x18C3A030: the fraction the accumulator starts a row with */
    static int32_t &FracStart() { return reinterpret_cast<int32_t &>(S4R_renderMask); }
    /* 0x18C76720: bytes per surface row */
    static int32_t &Pitch() { return GAME_VAR(int32_t, (GFX_ADDR(S4R_surfaceState) + 0x4)); }
    /* 0x18C76728: address of the destination surface */
    static uint32_t &SurfaceBase() { return GAME_VAR(uint32_t, (GFX_ADDR(S4R_surfaceState) + 0xC)); }
    /* 0x18C76724: first byte of the visible surface */
    static int32_t &SurfaceMin() { return GAME_VAR(int32_t, (GFX_ADDR(S4R_surfaceState) + 0x8)); }
    /* 0x18C7672C: first byte behind the visible surface */
    static int32_t &SurfaceMax() { return GAME_VAR(int32_t, (GFX_ADDR(S4R_surfaceState) + 0x10)); }
    /* 0x18C76304: bytes of one visible row, from its first byte */
    static int32_t &RowBytes() { return GAME_VAR(int32_t, GFX_ADDR(S4R_drawState)); }
    /* 0x18C76758: the unscaled source row of slot 5 (also read by the second draw of slot 1) */
    static uint16_t *&RawSourceRow() { return GAME_VAR(uint16_t *, (GFX_ADDR(S4R_engineCallbacks) + 0x1C)); }
    /* 0x18C7631C[index]: pointer to a second stream record (slot 5 indexes it by info) */
    static const uint8_t *&SecondRecord(uint32_t info) { return GAME_VAR(const uint8_t *, GFX_ADDR(S4R_accessoryIcons) + info * 4); }
    /* 0x18C33860: float factor of the row heights (the step of the scaled rows) */
    static const float &RowScale() { return constants::kRowScale; }
    /* 0x18C337BC: the dither mask of the second scaled pass (a colour column is dropped when mask & cols != 0) */
    static const int32_t &DitherMask() { return constants::kDitherMask; }
    /* 0x18C737E0: palette rows of 64 bytes, the first 64 bytes copied to 0x18C74BC0 for the object's palette index */
    static const uint8_t *PaletteRow(uint32_t index) { return reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(GFX_ADDR(S4R_playerColours) + index * 64u)); }
    /* 0x18C74A40: the 384-byte scratch copy of the main record that PixelShade::Scale scales in place */
    static uint8_t *ScaleSource() { return reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(GFX_ADDR(S4R_rowScratch))); }
    /* 0x18C74BC0: 64-byte scratch copy of a palette row (written by the main draw) */
    static uint8_t *PaletteCopy() { return reinterpret_cast<uint8_t *>(static_cast<uintptr_t>((GFX_ADDR(S4R_rowScratch) + 0x180))); }
    /* 0x18C74C00: 64-byte scratch copy of a record row (written by the main draw) */
    static uint8_t *RecordCopy() { return reinterpret_cast<uint8_t *>(static_cast<uintptr_t>((GFX_ADDR(S4R_rowScratch) + 0x1C0))); }
};

} /* namespace engine::gfxengine::objectdraw */

#endif
