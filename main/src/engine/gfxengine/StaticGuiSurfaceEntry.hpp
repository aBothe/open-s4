/*
 * StaticGuiSurfaceEntry.hpp - one row of the static gui surface table of GfxEngine.dll (14 rows at 0x18C33470).
 */
#ifndef S4R_ENGINE_GFXENGINE_STATICGUISURFACEENTRY_HPP
#define S4R_ENGINE_GFXENGINE_STATICGUISURFACEENTRY_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine::gfxengine {

struct StaticGuiSurfaceEntry {
    static constexpr int kCount = 14;
    static constexpr int kSizeClasses = 3; /* up to 800x600, up to 1024x768, larger */

    struct Size {
        int32_t width;
        int32_t height;
    };

    Size size[kSizeClasses];  /* +0x00 per size class */
    int32_t minimumClass;     /* +0x18 the surface is made when this is at most the size class + 1 */

    static const StaticGuiSurfaceEntry &At(int index)
    { return GAME_VAR(StaticGuiSurfaceEntry, 0x18C33470 + 0x1C * index); }
};
static_assert(sizeof(StaticGuiSurfaceEntry) == 0x1C, "StaticGuiSurfaceEntry");
static_assert(offsetof(StaticGuiSurfaceEntry, minimumClass) == 0x18, "StaticGuiSurfaceEntry::minimumClass");

} // namespace engine::gfxengine

#endif
