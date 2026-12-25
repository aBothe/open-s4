/*
 * GfxTemporaryText.hpp - the temporary text of IGfxEngine::SetTemporaryText, and 0x18C075D0 which draws it on the final
 * render surface.
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXTEMPORARYTEXT_HPP
#define S4R_ENGINE_GFXENGINE_GFXTEMPORARYTEXT_HPP

#include "engine/gfxengine/TemporaryText.hpp"
#include "msvc6.h"

namespace engine::gfxengine {

class GfxTemporaryText {
public:
    /* 0x18C075D0: cdecl, no arguments */
    static void Draw();

private:
    /* written by SetTemporaryText (0x18C07540) */
    static const char *Text()     { return s_temporaryText; }
    static int32_t &X()           { return GAME_VAR(int32_t, 0x18C40930); }
    static int32_t &Y()           { return GAME_VAR(int32_t, 0x18C40934); }
    static int32_t &FontHeight()  { return GAME_VAR(int32_t, 0x18C4092C); }
    static int32_t &FontWidth()   { static int32_t value = {}; return value; }
    static uint32_t &Color()      { return GAME_VAR(uint32_t, 0x18C40928); }
    /* the string "Hallo" in the DLL's data */
    static const char *DebugText() { return "Hallo"; }
};

} /* namespace engine::gfxengine */

#endif
