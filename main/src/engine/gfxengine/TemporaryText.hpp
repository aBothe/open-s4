/*
 * TemporaryText.hpp - the text of IGfxEngine::SetTemporaryText: the drawing parameters (0x18C40928) and the string.
 */
#ifndef S4R_ENGINE_GFXENGINE_TEMPORARYTEXT_HPP
#define S4R_ENGINE_GFXENGINE_TEMPORARYTEXT_HPP

#include <stddef.h>
#include "engine/gfxengine/GfxVariables.hpp"
#include "msvc6.h"

namespace engine::gfxengine {

inline char s_temporaryText[0x100] = {};   /* 0x18C4095C */

struct TemporaryText {
    static constexpr size_t kMaxLength = 0xFF;

    uint32_t color;       /* +0x00 SetTextColor */
    int32_t fontHeight;   /* +0x04 CreateFontA nHeight */
    int32_t x;            /* +0x08 TextOutA */
    int32_t y;            /* +0x0C */
    uint32_t unk10;       /* +0x10 not written by SetTemporaryText */
    int32_t fontWidth;    /* +0x14 CreateFontA nWidth */

    static TemporaryText &Parameters() { return GAME_VAR(TemporaryText, GFX_ADDR(S4R_textParameters)); }
    static char *Buffer() { return s_temporaryText; }   /* kMaxLength + 1 bytes */
};
static_assert(offsetof(TemporaryText, fontWidth) == 0x14, "TemporaryText::fontWidth");
static_assert(sizeof(TemporaryText) == 0x18, "TemporaryText");

} /* namespace engine::gfxengine */

#endif
