/* GfxObjectBlock.hpp - the object info block of SetGfxObject at 0x18C3A038 (0xB8 dwords; the fields are not named) */
#ifndef S4R_ENGINE_GFXENGINE_GFXOBJECTBLOCK_HPP
#define S4R_ENGINE_GFXENGINE_GFXOBJECTBLOCK_HPP

#include <stdint.h>

namespace engine::gfxengine {

struct GfxObjectBlock {
    static constexpr uint32_t kDwords = 0xB8;
    static constexpr uint32_t kNone = 0xFFFF0001; /* the first dword without an object */

    uint32_t dwords[kDwords];

    static GfxObjectBlock &Instance()
    {
        static GfxObjectBlock value = {{kNone, kNone, kNone}};
        return value;
    }
};

static_assert(sizeof(GfxObjectBlock) == 0x2E0, "GfxObjectBlock size");

} /* namespace engine::gfxengine */

#endif
