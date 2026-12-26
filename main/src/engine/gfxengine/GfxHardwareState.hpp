/*
 * GfxHardwareState.hpp - GfxHardwareState: the globals that the hardware init reads and writes.
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXHARDWARESTATE_HPP
#define S4R_ENGINE_GFXENGINE_GFXHARDWARESTATE_HPP

#include "engine/gfxengine/ObjectProcSlot.hpp"
#include "engine/gfxengine/GfxVariables.hpp"
#include "msvc6.h"

/* 0x18C3A030: 0xFFFF0000 at start; a C symbol because the fill loops' inline asm reads it */
extern "C" uint32_t S4R_renderMask;

namespace engine::gfxengine {

struct GfxHardwareState {
    static constexpr int kProcCount = 7;

    /* hardware object rendering: the object textures, the picture managers and the cache */
    static uint8_t &ObjectHardwareActive() { return GAME_VAR(uint8_t, (GFX_ADDR(S4R_viewState) + 0x8A)); }
    /* the seven object draw routines (addresses of GfxEngine.dll), at 0x18C7673C..0x18C76754 */
    static uint32_t *ObjectProcs() { return &GAME_VAR(uint32_t, GFX_ADDR(S4R_engineCallbacks)); }
    static uint32_t &ObjectProc(ObjectProcSlot slot) { return ObjectProcs()[static_cast<int>(slot)]; }
    /* 8 triples that are passed to 0x18C22D10 */
    static const uint32_t *TableTriple(uint32_t i) { return &GAME_VAR(uint32_t, (GFX_ADDR(S4R_playerColours) + 0x20C) + 12 * i); }
    /* the view width (0x18C38FF8) is MapViewGeometry::ViewWidth(); the scale bits (0x18C39060, and their copy at
     * 0x18C407A0) are GfxViewState::TriangleScaleBits() and CameraViewState::TriangleScaleCopy() */
    static uint32_t &CacheDivisor() { static uint32_t value = 0x10000; return value; }  /* view width / 24 */
    static uint32_t &CacheMask() { return S4R_renderMask; }     /* 0xFFFF0000 (RenderMask of the view) */
};

} // namespace engine::gfxengine

#endif
