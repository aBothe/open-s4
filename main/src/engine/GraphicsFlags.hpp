/* engine/GraphicsFlags.hpp - GraphicsFlags: the graphics options, from the config files to GfxEngine */
#ifndef S4R_ENGINE_GRAPHICSFLAGS_HPP
#define S4R_ENGINE_GRAPHICSFLAGS_HPP

#include <stdint.h>

/* The bits of SGfxRenderConfiguration::flags (IGfxEngine.hpp), whose values GfxEngine.dll fixes. The same flags hold the
 * settings of the config files (config::CConfigManager::Graphics).
 *
 * Hardware rendering has three states: none (software), the landscape, or the landscape and the objects. Object
 * hardware only exists on top of landscape hardware, so it is asked for and tested as LandscapeAndObjectHardware.
 * Change the flags with WithGraphicsFlag, which keeps that rule. */
enum class GraphicsFlags : uint32_t {
    None = 0,
    LandscapeHardware = 0x01,          /* GameSettings.cfg LandscapeHardware */
    ObjectHardwareBit = 0x02,          /* the raw bit: not an option on its own (only GfxEngine's probes set it alone) */
    LandscapeAndObjectHardware = 0x03, /* GameSettings.cfg ObjectHardware */
    HighTextureQuality = 0x04,         /* GameSettings.cfg TextureQuality: 0 low, else high */
    TextureFiltering = 0x08,           /* GameSettings.cfg Filtering: linear sampling of the hardware objects */
    PureSoftware = 0x10,               /* Video.cfg PureSoftwareMode */
    ForceBlit = 0x20,                  /* Video.cfg ForceBlit: no page flipping in fullscreen */
    Unknown40 = 0x40,                  /* not from the config; the minimap draw is skipped and other GUI surfaces are made */
};

constexpr GraphicsFlags operator|(GraphicsFlags a, GraphicsFlags b)
{
    return static_cast<GraphicsFlags>(static_cast<uint32_t>(a) | static_cast<uint32_t>(b));
}
constexpr GraphicsFlags operator&(GraphicsFlags a, GraphicsFlags b)
{
    return static_cast<GraphicsFlags>(static_cast<uint32_t>(a) & static_cast<uint32_t>(b));
}
constexpr GraphicsFlags operator~(GraphicsFlags a)
{
    return static_cast<GraphicsFlags>(~static_cast<uint32_t>(a));
}

/* true when all bits of f are set */
constexpr bool HasGraphicsFlag(GraphicsFlags flags, GraphicsFlags f) { return (flags & f) == f; }

/* flags with f switched on or off. Switching the landscape hardware off switches the object hardware off too; to
 * switch only the objects off, pass ObjectHardwareBit. */
constexpr GraphicsFlags WithGraphicsFlag(GraphicsFlags flags, GraphicsFlags f, bool on)
{
    if (on)
        return flags | f;
    if ((f & GraphicsFlags::LandscapeHardware) != GraphicsFlags::None)
        f = f | GraphicsFlags::ObjectHardwareBit;
    return flags & ~f;
}

static_assert(WithGraphicsFlag(GraphicsFlags::None, GraphicsFlags::LandscapeAndObjectHardware, true)
                  == (GraphicsFlags::LandscapeHardware | GraphicsFlags::ObjectHardwareBit),
              "objects bring the landscape");
static_assert(WithGraphicsFlag(GraphicsFlags::LandscapeAndObjectHardware, GraphicsFlags::LandscapeHardware, false)
                  == GraphicsFlags::None,
              "no objects without the landscape");
static_assert(WithGraphicsFlag(GraphicsFlags::LandscapeAndObjectHardware, GraphicsFlags::ObjectHardwareBit, false)
                  == GraphicsFlags::LandscapeHardware,
              "the landscape stays without the objects");

#endif /* S4R_ENGINE_GRAPHICSFLAGS_HPP */
