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

    static const StaticGuiSurfaceEntry &At(int index); /* the table of GfxEngine.dll at 0x18C33470 */
};
inline constexpr StaticGuiSurfaceEntry kStaticGuiSurfaces[StaticGuiSurfaceEntry::kCount] = {
    {{{281, 210}, {281, 210}, {281, 210}}, 1},
    {{{591, 98}, {815, 98}, {1071, 98}}, 1},
    {{{400, 400}, {400, 400}, {400, 400}}, 1},
    {{{160, 345}, {160, 345}, {160, 345}}, 1},
    {{{210, 168}, {210, 168}, {210, 168}}, 2},
    {{{210, 256}, {210, 256}, {210, 256}}, 3},
    {{{210, 40}, {210, 40}, {210, 40}}, 1},
    {{{296, 98}, {296, 98}, {296, 98}}, 1},
    {{{32, 32}, {32, 32}, {32, 32}}, 1},
    {{{2, 2}, {2, 2}, {210, 256}}, 3},
    {{{250, 20}, {250, 20}, {250, 20}}, 1},
    {{{256, 50}, {256, 50}, {256, 50}}, 1},
    {{{70, 20}, {70, 20}, {70, 20}}, 1},
    {{{2, 2}, {2, 2}, {210, 256}}, 3},
};

inline const StaticGuiSurfaceEntry &StaticGuiSurfaceEntry::At(int index) { return kStaticGuiSurfaces[index]; }

static_assert(sizeof(StaticGuiSurfaceEntry) == 0x1C, "StaticGuiSurfaceEntry");
static_assert(offsetof(StaticGuiSurfaceEntry, minimumClass) == 0x18, "StaticGuiSurfaceEntry::minimumClass");

} // namespace engine::gfxengine

#endif
