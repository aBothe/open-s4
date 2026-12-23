/*
 * AccessoryIcons.hpp - the accessory icons of IGfxEngine::PutAccessoryIcon.
 */
#ifndef S4R_ENGINE_GFXENGINE_ACCESSORYICONS_HPP
#define S4R_ENGINE_GFXENGINE_ACCESSORYICONS_HPP

#include "msvc6.h"

namespace engine::gfxengine {

class AccessoryIcons {
public:
    static constexpr int kCount = 0x100;

    static bool IsValidIndex(int index) { return index >= 0 && index < kCount; }
    static void **Icons() { return reinterpret_cast<void **>(uintptr_t(0x18C7631C)); }  /* kCount pointers */
    static uint32_t &PaletteIndex() { return GAME_VAR(uint32_t, 0x18C76758); }         /* one for all icons */
};

} /* namespace engine::gfxengine */

#endif
