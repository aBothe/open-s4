/*
 * ObjectDrawSlot0Globals.hpp - the GfxEngine.dll globals that the software object draw at 0x18C160A0 (ObjectDrawSlot0)
 * reads or writes. Names are GUESSES from their use in that draw.
 */
#ifndef S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWSLOT0GLOBALS_HPP
#define S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWSLOT0GLOBALS_HPP

#include <stdint.h>
#include "engine/gfxengine/GfxVariables.hpp"
#include "engine/gfxengine/GfxHardwareState.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawGlobals.hpp"
#include "msvc6.h"

namespace engine::gfxengine::objectdraw {

struct ObjectDrawSlot0Globals {
    /* clip limits of the view in units (x: 0x18C38FD8, y: 0x18C38FDC) and the lower x limit of the extent test (0x18C39028) */
    static int32_t &ClipRight() { return GAME_VAR(int32_t, (GFX_ADDR(S4R_renderConfig) + 0x10)); }
    static int32_t &ClipBottom() { return GAME_VAR(int32_t, (GFX_ADDR(S4R_renderConfig) + 0x14)); }
    static int32_t &ClipLeft() { return GAME_VAR(int32_t, (GFX_ADDR(S4R_viewState) + 0x38)); }

    /* the zoom factor as a float (0x18C39060, the same word as CameraViewState::TriangleScale()) */
    static float &ScaleFactor() { return GAME_VAR(float, (GFX_ADDR(S4R_viewState) + 0x70)); }

    /* the start value of the horizontal accumulator of every row (0x18C3A030, the same word as GfxHardwareState::CacheMask()) */
    static uint32_t &InitialAccumulator() { return S4R_renderMask; }

    /* a pointer to the int32 extent table (0x18C76738): entry b0 gives the horizontal extent, entry b1 the vertical one */
    static int32_t *&ExtentTable() { return GAME_VAR(int32_t *, (GFX_ADDR(S4R_surfaceState) + 0x1C)); }

    /* the destination surface: first pixel byte (0x18C76728), row pitch in bytes (0x18C76720), the clip window
     * as byte addresses (first byte 0x18C76724, behind-last byte 0x18C7672C) and the row width in bytes (0x18C76304) */
    static uint8_t *&SurfaceBase() { return GAME_VAR(uint8_t *, (GFX_ADDR(S4R_surfaceState) + 0xC)); }
    static int32_t &SurfacePitch() { return GAME_VAR(int32_t, (GFX_ADDR(S4R_surfaceState) + 0x4)); }
    static uint8_t *&SurfaceLow() { return GAME_VAR(uint8_t *, (GFX_ADDR(S4R_surfaceState) + 0x8)); }
    static uint8_t *&SurfaceHigh() { return GAME_VAR(uint8_t *, (GFX_ADDR(S4R_surfaceState) + 0x10)); }
    static int32_t &RowBytes() { return GAME_VAR(int32_t, GFX_ADDR(S4R_drawState)); }

    /* the per-pixel step of the horizontal accumulator: 0x18C76318 holds a pointer to the int32 (the value is *ptr) */
    static int32_t &PixelStep() { return *ObjectDrawGlobals::Step(); }

    /* the table of record pointers, indexed by the flag byte of the info block (0x18C7631C, one pointer per index) */
    static uint16_t *&Record(uint32_t index) { return GAME_VAR(uint16_t *, GFX_ADDR(S4R_accessoryIcons) + index * 4); }

    /* the three queues the draw appends to: list A (12-byte records at 0x18C75460, count 0x18C74234), list B (20-byte
     * records at 0x18C75B20, count 0x18C7630C), list C (20-byte records at 0x18C73A4C, count 0x18C76308) */
    static uint32_t &ListACount() { return GAME_VAR(uint32_t, (GFX_ADDR(S4R_objectCounts) + 0x4)); }
    static uint32_t &ListBCount() { return GAME_VAR(uint32_t, (GFX_ADDR(S4R_drawState) + 0x8)); }
    static uint32_t &ListCCount() { return GAME_VAR(uint32_t, (GFX_ADDR(S4R_drawState) + 0x4)); }
    static int32_t *ListARecord(uint32_t index) { return reinterpret_cast<int32_t *>(uintptr_t(GFX_ADDR(S4R_objectListA) + index * 12u)); }
    static int32_t *ListBRecord(uint32_t index) { return reinterpret_cast<int32_t *>(uintptr_t(GFX_ADDR(S4R_objectListB) + index * 20u)); }
    static int32_t *ListCRecord(uint32_t index) { return reinterpret_cast<int32_t *>(uintptr_t(GFX_ADDR(S4R_objectListC) + index * 20u)); }

    /* the palette table (64-byte entries, 0x18C737E0) and the three scratch blocks the draw copies into: the
     * 0x180-byte block at 0x18C74A40 (also the first row the scaler reads), 0x18C74BC0 and 0x18C74C00 */
    static uint8_t *PaletteEntry(uint32_t index) { return reinterpret_cast<uint8_t *>(uintptr_t(GFX_ADDR(S4R_playerColours) + index * 64u)); }
    static uint8_t *ScratchRow() { return reinterpret_cast<uint8_t *>(uintptr_t(GFX_ADDR(S4R_rowScratch))); }
    static uint8_t *ScratchPalette() { return reinterpret_cast<uint8_t *>(uintptr_t((GFX_ADDR(S4R_rowScratch) + 0x180))); }
    static uint8_t *ScratchTable() { return reinterpret_cast<uint8_t *>(uintptr_t((GFX_ADDR(S4R_rowScratch) + 0x1C0))); }
};

} /* namespace engine::gfxengine::objectdraw */

#endif
