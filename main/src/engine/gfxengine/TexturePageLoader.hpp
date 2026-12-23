/*
 * TexturePageLoader.hpp - 0x18C0F780, "Read in all texture pages": the texture set, and in software mode the
 * luminance tables.
 */
#ifndef S4R_ENGINE_GFXENGINE_TEXTUREPAGELOADER_HPP
#define S4R_ENGINE_GFXENGINE_TEXTUREPAGELOADER_HPP

namespace engine::gfxengine {

class TexturePageLoader {
public:
    /* 0x18C0F780 (thiscall in the listing, ecx unused, no stack arguments, bool in al) */
    static bool Run();
};

} // namespace engine::gfxengine

#endif
