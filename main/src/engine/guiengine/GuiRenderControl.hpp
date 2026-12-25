/* GuiRenderControl.hpp - the control draw function of GuiEngine2.dll (0x188040E0, image base 0x18800000).
 * Ported from the listing: cdecl, five stack arguments, plain `ret` (the caller pops them), result in al (bool). */
#ifndef S4R_GUI_GUIRENDERCONTROL_HPP
#define S4R_GUI_GUIRENDERCONTROL_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/guiengine/GuiControl.hpp"
#include "engine/guiengine/GuiDialogRecord.hpp"

namespace engine::guiengine {

class GuiRenderControl {
public:
    /* The out block of the owner lookup (the owner's slot 0 writes it, the originals reserve 0x2D0 bytes on the stack):
     * image at +0 (the owner image block), palette at +4 (the 256-word palette of the owner). */
    struct OwnerImageBlock {
        uint32_t image;
        uint32_t palette;
        uint8_t rest[0x2D0 - 8];
    };

    /* 0x188040E0 (cdecl, plain ret, 5 stack arguments): draws one control into the surface.
     *   dst:    byte address of the surface origin (arg0)
     *   stride: row pitch of the surface in bytes (arg1)
     *   surfW:  surface width in pixels; the control must end at or before it (arg2)
     *   surfH:  surface height in rows; the control must end at or before it (arg3)
     *   ctrl:   the control (arg4); type 9 (owner image) returns false at once, without a trace
     * Returns true when the control was drawn (or has nothing more to draw), false after a failed owner lookup, bounds or
     * palette check. The original's trace messages (BB_Support, category 0) are kept. */
    static bool CC_CDECL Draw(uint8_t *dst, int32_t stride, int32_t surfW, int32_t surfH, GuiControl *ctrl);

private:
    /* the background of the control (every kind but 7 and 8): the dialog flags choose the fill (0x18802510, the grey palette
     * copy with 0x1F in entries 0 and 1, or 0x18802150 with the palette itself) */
    static void DrawBackground(uint8_t *dst, int32_t stride, const GuiControl *ctrl, const GuiDialogRecord *dialog,
                               const uint8_t *image, const uint16_t *palette);
    /* the bar (kind 0xA): two shaded column passes and the frame. Always true. */
    static bool DrawBar(uint8_t *dst, int32_t stride, const GuiControl *ctrl);
    /* every other kind: the owner image blit (0x18801670 / 0x18801810 / 0x188019F0 / 0x18801BD0 / 0x18801DA0) */
    static bool DrawImage(uint8_t *dst, int32_t stride, int32_t surfW, int32_t surfH, GuiControl *ctrl,
                          OwnerImageBlock *out);
    /* the caret tail of the draw (kinds above 0x12, 4, 14, 15, hidden controls, and after the blit): true */
    static bool DrawCaret(uint8_t *dst, int32_t stride, const GuiControl *ctrl);
};

} /* namespace engine::guiengine */

#endif
