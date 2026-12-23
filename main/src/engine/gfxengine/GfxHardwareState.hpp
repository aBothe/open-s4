/*
 * GfxHardwareState.hpp - GfxHardwareState: the globals that the hardware init reads and writes.
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXHARDWARESTATE_HPP
#define S4R_ENGINE_GFXENGINE_GFXHARDWARESTATE_HPP

#include "msvc6.h"

namespace engine::gfxengine {

struct GfxHardwareState {
    static constexpr int kProcCount = 7;

    /* hardware object rendering: the object textures, the picture managers and the cache */
    static bool ObjectHardware() { return GAME_VAR(uint8_t, 0x18C3907A) != 0; }
    /* the seven object draw routines (addresses of GfxEngine.dll), at 0x18C7673C..0x18C76754 */
    static uint32_t *ObjectProcs() { return &GAME_VAR(uint32_t, 0x18C7673C); }
    /* 8 triples that are passed to 0x18C22D10 */
    static const uint32_t *TableTriple(uint32_t i) { return &GAME_VAR(uint32_t, 0x18C739EC + 12 * i); }
    static uint32_t &Unknown407A0() { return GAME_VAR(uint32_t, 0x18C407A0); }  /* a copy of 0x18C39060 */
    static uint32_t Unknown39060() { return GAME_VAR(uint32_t, 0x18C39060); }
    static int32_t ViewWidth() { return GAME_VAR(int32_t, 0x18C38FF8); }        /* the viewport width of the landscape draw */
    static uint32_t &CacheDivisor() { return GAME_VAR(uint32_t, 0x18C3A028); }  /* view width / 24 */
    static uint32_t &CacheMask() { return GAME_VAR(uint32_t, 0x18C3A030); }
};

} // namespace engine::gfxengine

#endif
