/* engine/GfxConfigFlags.hpp - the bits of SGfxRenderConfiguration::flags (IGfxEngine.hpp) */
#ifndef S4R_GFXCONFIGFLAGS_HPP
#define S4R_GFXCONFIGFLAGS_HPP

#include <stdint.h>

namespace engine {

enum class GfxConfigFlags : uint32_t {
    None         = 0,
    LandscapeHw  = 0x01,
    ObjectHw     = 0x02,
    TextureHq    = 0x04,
    Filtering    = 0x08,
    PureSoftware = 0x10,
    ForceBlit    = 0x20,
    Unknown40    = 0x40, /* meaning not known: the minimap draw is skipped and other GUI surfaces are made */
};

constexpr GfxConfigFlags operator|(GfxConfigFlags a, GfxConfigFlags b)
{
    return static_cast<GfxConfigFlags>(static_cast<uint32_t>(a) | static_cast<uint32_t>(b));
}
constexpr GfxConfigFlags operator&(GfxConfigFlags a, GfxConfigFlags b)
{
    return static_cast<GfxConfigFlags>(static_cast<uint32_t>(a) & static_cast<uint32_t>(b));
}
constexpr GfxConfigFlags operator~(GfxConfigFlags a)
{
    return static_cast<GfxConfigFlags>(~static_cast<uint32_t>(a));
}

} /* namespace engine */

#endif /* S4R_GFXCONFIGFLAGS_HPP */
