/*
 * LandscapeColourRamps.hpp - LandscapeColourRamps: the start of the object at 0x18C76B98: one colour and two ramps of
 * 16 A8R8G8B8 colours that the landscape draws index (0x18C76B9C and 0x18C76BDC). The name is from that use.
 * 0x18C27D30 (rebuilt) fills them.
 */
#ifndef S4R_ENGINE_GFXENGINE_LANDSCAPECOLOURRAMPS_HPP
#define S4R_ENGINE_GFXENGINE_LANDSCAPECOLOURRAMPS_HPP

#include <stddef.h>
#include "engine/gfxengine/GfxVariables.hpp"
#include "msvc6.h"
#include "engine/gfxengine/LandscapeShadeTable.hpp"

namespace engine::gfxengine {

struct LandscapeColourRamps {
    static LandscapeColourRamps *Instance() { return &GAME_VAR(LandscapeColourRamps, GFX_ADDR(S4R_landscapeColours)); }

    uint32_t colour00;        /* +0x00 */
    uint32_t ramp04[16];      /* +0x04: 8 greys (black to white), 7 white, 1 black */
    uint32_t ramp44[16];      /* +0x44: 8 black, 7 fading colours; [15] is not set here (the object goes on) */

    uint8_t unknown84[0x1844 - 0x84];   /* +0x84 (the object goes on: the tile transitions, CellFlagTable) */
    LandscapeShadeTable shadeTable;     /* +0x1844 */

    /* 0x18C27D30 */
    void Fill();

    /* 0x18C15C70 (thiscall, three stack arguments): a lookup in the shade table from its entry [0][8][0][0] (+0x2844):
     * the low byte of the diffuse colour of the entry index = nextBits + 8 * ((flag << 7) + lowBits) places on. The
     * callers pass three 3-bit values: flag is CellFlagTable::Flag(), lowBits and nextBits are the low and the next three
     * bits of a cell's flags3 byte. */
    uint32_t Lookup(uint32_t flag, uint32_t lowBits, uint32_t nextBits) const;

    /* the first entries of ramp04 (0x18C76B9C) and ramp44 (0x18C76BDC) of the object at Instance() */
    static uint32_t &Ramp04First() { return Instance()->ramp04[0]; }
    static uint32_t &Ramp44First() { return Instance()->ramp44[0]; }
};

static_assert(offsetof(LandscapeColourRamps, ramp04) == 0x04, "ramp04");
static_assert(offsetof(LandscapeColourRamps, ramp44) == 0x44, "ramp44");
static_assert(offsetof(LandscapeColourRamps, shadeTable) == 0x1844, "shadeTable");
static_assert(sizeof(LandscapeColourRamps) == 0x8611 * 4, "the whole of S4R_landscapeColours");

/* hook entry of 0x18C27D30 (thiscall) */
void CC_THISCALL S4R_LandscapeColourRamps_Fill(LandscapeColourRamps *self);

} // namespace engine::gfxengine

#endif
