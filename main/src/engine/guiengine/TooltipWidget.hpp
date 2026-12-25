/* TooltipWidget.hpp - one tooltip record of GuiEngine2 (0x150 bytes). The plain and the ext tooltip are the two objects below. */
#ifndef S4R_GUI_TOOLTIPWIDGET_HPP
#define S4R_GUI_TOOLTIPWIDGET_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine::guiengine {

struct TooltipWidget {
    int32_t surfaceId;      /* +0x00 GUI surface id of the tooltip */
    int32_t dialogId;       /* +0x04 dialog id of the owner, -1 when none (the ext tooltip) */
    char text[0x12C];       /* +0x08 text, at most 0x12B chars, NUL-terminated by SetText */
    int32_t x;              /* +0x134 (guess: left) */
    int32_t y;              /* +0x138 (guess: top) */
    int32_t w;              /* +0x13C (guess: width) */
    int32_t h;              /* +0x140 (guess: height) */
    uint8_t pad144[4];      /* +0x144 */
    uint8_t hasSurface;     /* +0x148 the GUI surface exists (ReleaseSurface clears it) */
    uint8_t suppressed;     /* +0x149 the plain tooltip was hidden; blocks a new show until the next hover (guess) */
    uint8_t active;         /* +0x14A tooltips enabled (EnableTooltipsExt) */
    uint8_t pad14B;         /* +0x14B */
    int32_t controlIndex;   /* +0x14C (guess) */

    /* 0x18807B10: copies at most 0x12B chars of src into text and terminates it */
    void SetText(const char *src);
    /* 0x18807F20: hides and destroys the surface; false when there is none or it cannot be destroyed */
    bool ReleaseSurface();
    /* 0x18807AB0 / 0x18807AF0 (atexit stubs of the DLL, run when it is unloaded): release the surface of the plain / the
     * ext tooltip. Once ~IGuiEngine has cleared the gfx handle this does nothing. */
    static void CC_CDECL ReleasePlainAtExit();
    static void CC_CDECL ReleaseExtAtExit();
};

static_assert(sizeof(TooltipWidget) == 0x150, "TooltipWidget is 0x150 bytes");
static_assert(offsetof(TooltipWidget, text) == 0x08, "text at +0x08");
static_assert(offsetof(TooltipWidget, x) == 0x134, "x at +0x134");
static_assert(offsetof(TooltipWidget, hasSurface) == 0x148, "hasSurface at +0x148");
static_assert(offsetof(TooltipWidget, active) == 0x14A, "active at +0x14A");
static_assert(offsetof(TooltipWidget, controlIndex) == 0x14C, "controlIndex at +0x14C");

/* the plain tooltip (SetTooltip) and the ext tooltip (SetTooltipExt, EnableTooltipsExt, the owner surface of CloseDialog) */
/* the start values are those of the constructors 0x18807B50 (plain) and 0x18807B90 (ext); the DLL's records at 0x18811D30 and
 * 0x18811BD8 are unused */
inline TooltipWidget PlainTooltip{10, -1, {}, 0, 0, 0, 0, {1}, 0, 0, 1, 0, 0};
inline TooltipWidget ExtTooltip{7, -1, {}, 0, 0, 0, 0, {1}, 0, 0, 1, 0, -1};

} /* namespace engine::guiengine */

#endif
