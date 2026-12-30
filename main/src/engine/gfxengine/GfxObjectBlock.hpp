/* GfxObjectBlock.hpp - the object info block of SetGfxObject at 0x18C3A038 (0xB8 dwords) */
#ifndef S4R_ENGINE_GFXENGINE_GFXOBJECTBLOCK_HPP
#define S4R_ENGINE_GFXENGINE_GFXOBJECTBLOCK_HPP

#include <stddef.h>
#include <stdint.h>
#include "engine/gfxengine/drawobjects/ObjectRecord.hpp"

namespace engine::gfxengine {

/* GUESS: the names */
struct GfxObjectBlock {
    static constexpr uint32_t kDwords = 0xB8;
    static constexpr int32_t kNone = static_cast<int32_t>(0xFFFF0001u); /* id without an object */

    int32_t id;                        /* +0x00 negative: no object */
    int32_t mapX;                      /* +0x04 */
    int32_t mapY;                      /* +0x08 */
    drawobjects::ObjectRecord record;  /* +0x0C */
    uint8_t draw;                      /* +0x2DC nonzero: draw it */
    uint8_t unknown2DD[3];

    static GfxObjectBlock &Instance()
    {
        static GfxObjectBlock value = {kNone, kNone, kNone, {}, 0, {}};
        return value;
    }
};

static_assert(offsetof(GfxObjectBlock, record) == 0x0C, "GfxObjectBlock::record");
static_assert(offsetof(GfxObjectBlock, draw) == 0x2DC, "GfxObjectBlock::draw");
static_assert(sizeof(GfxObjectBlock) == 0x2E0, "GfxObjectBlock size");

} /* namespace engine::gfxengine */

#endif
