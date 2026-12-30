/*
 * GuiFontTemplate.hpp - GuiFontTemplate: one record of kFontTemplates (GuiEngineConstants.hpp), the fields that Init gives
 * to CreateFontA.
 */
#ifndef S4R_ENGINE_GUIENGINE_GUIFONTTEMPLATE_HPP
#define S4R_ENGINE_GUIENGINE_GUIFONTTEMPLATE_HPP

#include <stddef.h>
#include <stdint.h>
#include "engine/guiengine/GuiEngineConstants.hpp"

namespace engine::guiengine {

struct GuiFontTemplate {
    int32_t height;             /* +0x00 */
    int32_t width;              /* +0x04 */
    int32_t weight;             /* +0x08 */
    uint8_t unknown0C[0x14];    /* +0x0C */
    uint8_t highQuality;        /* +0x20 nonzero: quality 4 (antialiased) */
    uint8_t unknown21;          /* +0x21 */
    char faceName[0x54 - 0x22]; /* +0x22 */
};

static_assert(offsetof(GuiFontTemplate, highQuality) == 0x20, "GuiFontTemplate::highQuality");
static_assert(offsetof(GuiFontTemplate, faceName) == 0x22, "GuiFontTemplate::faceName");
static_assert(sizeof(GuiFontTemplate) == kFontRecordBytes, "GuiFontTemplate size");

} // namespace engine::guiengine

#endif
