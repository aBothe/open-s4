/*
 * GfxCursorState.hpp - GfxCursorState: the globals of the mouse cursor (written by the common init, undone by the
 * device destructor).
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXCURSORSTATE_HPP
#define S4R_ENGINE_GFXENGINE_GFXCURSORSTATE_HPP

#include "engine/gfxengine/GfxResources.hpp"
#include "engine/gfxengine/GfxVariables.hpp"
#include "msvc6.h"

namespace engine::gfxengine {

struct GfxCursorState {
    static constexpr int kCursorCount = GfxResources::kCursorCount;

    static uint8_t &CursorShown() { return GAME_VAR(uint8_t, GFX_ADDR(S4R_cursorKeys)); }       /* 0: ShowCursor(1) is owed */
    static uint32_t &Unknown38FAC() { return GAME_VAR(uint32_t, (GFX_ADDR(S4R_cursorKeys) + 0x4)); }     /* set to -1 by the common init */
    static uint32_t &ClassCursor() { return GAME_VAR(uint32_t, (GFX_ADDR(S4R_cursorSettings) + 0x8)); }      /* the class cursor to restore, or 0 */
    static uint32_t &Instance() { return GAME_VAR(uint32_t, (GFX_ADDR(S4R_cursorSettings) + 0xC)); }         /* the engine's own HINSTANCE; nothing reads it (GfxResources) */
    static uint8_t &CursorClipped() { return GAME_VAR(uint8_t, (GFX_ADDR(S4R_cursorSettings) + 0x10)); }      /* ClipCursor is active */
    static uint32_t *Cursors() { return &GAME_VAR(uint32_t, (GFX_ADDR(S4R_guiFill) + 0x6C)); }         /* kCursorCount HCURSORs */
};

} // namespace engine::gfxengine

#endif
