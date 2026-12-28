/* GuiTooltipDraw.hpp - the tooltip drawing of GuiEngine2 (0x18807BD0, 0x18808020, 0x18808350) and the two tooltip record
 * constructors (0x18807B50, 0x18807B90), all on TooltipWidget. Every member takes `self` in place of the thiscall `this`
 * (ecx); the other arguments follow the listing of GuiEngine2.dll (image base 0x18800000). */
#ifndef S4R_GUI_GUITOOLTIPDRAW_HPP
#define S4R_GUI_GUITOOLTIPDRAW_HPP

#include <stddef.h>
#include <stdint.h>
#include <windows.h>
#include "msvc6.h"
#include "engine/guiengine/TooltipWidget.hpp"

namespace engine::guiengine {

class TooltipDraw {
public:
    /* The 0x24-byte control record that the tooltip code builds on its stack and passes to the text renderer (0x18804820).
     * The fields are those of GuiControl (type, textSlot, font, flags, dirty). The tooltip code writes only some of them; the
     * others are zeroed here, where the original leaves stack garbage (the renderer does not read them for the kinds used). */
    struct DrawItem {
        uint16_t left;        /* +0x00: 2 */
        uint16_t top;         /* +0x02: 2 */
        uint16_t width;       /* +0x04: the text width, or the dialog width */
        uint16_t height;      /* +0x06: the text height, or the dialog height */
        uint8_t pad08[0x10];  /* +0x08 .. +0x17 (zeroed) */
        uint8_t type;         /* +0x18: 0x0E (ShowAt) or 0x0F (ShowForDialog, RepaintForDialog) */
        uint8_t textSlot;     /* +0x19 (zeroed) */
        uint8_t font;         /* +0x1A: 8 (ShowAt, the font of Measure) or 6 */
        uint8_t flags;        /* +0x1B: 0, the renderer tests bit 8 */
        uint8_t pad1C[2];     /* +0x1C .. +0x1D (zeroed) */
        uint8_t value;        /* +0x1E (zeroed) */
        uint8_t pad1F;        /* +0x1F (zeroed) */
        uint8_t mode;         /* +0x20: 4 (ShowAt) or 6 (guess: a draw mode) */
        uint8_t pad21[2];     /* +0x21 .. +0x22 (zeroed) */
        uint8_t dirty;        /* +0x23: 1 */
    };

    /* 0x18807B50 (thiscall, no stack args, returns this): the plain tooltip record. Clears the text, sets surface id 10,
     * dialog id -1, no surface, enabled (active). The geometry x, y, w, h is not written. */
    static TooltipWidget *ConstructPlain(TooltipWidget *self);

    /* 0x18807B90 (thiscall, no stack args, returns this): the ext tooltip record. ConstructPlain, then the text is cleared
     * again, surface id 7 and controlIndex -1. */
    static TooltipWidget *ConstructExt(TooltipWidget *self);

    /* 0x18807BD0 (thiscall, ret 8, args x and y): places the tooltip at (x, y), clips it to the output, creates its surface
     * and paints it (background, frame, text). Returns false when a step fails (the step traces its message); returns true
     * when the tooltip is disabled (not active). Sets hasSurface on success. */
    static bool ShowAt(TooltipWidget *self, int32_t x, int32_t y);

    /* 0x18808020 (thiscall, ret 0): places the tooltip over the dialog of controlIndex (the first visible dialog from the
     * last one when controlIndex is negative), creates its surface and paints it. Same results as ShowAt. */
    static bool ShowForDialog(TooltipWidget *self);

    /* 0x18808350 (thiscall, ret 0): repaints the existing surface of the dialog of controlIndex (no clipping, no creation).
     * Returns true when the tooltip is disabled; false when it has no surface, no output, no dialog or the paint fails. */
    static bool RepaintForDialog(TooltipWidget *self);

private:
    /* 0x18804820 (cdecl, 2 args: the DC, the control record). Not ported in this wave; called through its original address. */
    static void RenderItem(HDC dc, DrawItem *item);
    /* the record the tooltip code draws, with the fields that ShowAt, ShowForDialog and RepaintForDialog set */
    static DrawItem MakeItem(uint16_t width, uint16_t height, uint8_t type, uint8_t font, uint8_t mode);
};

static_assert(sizeof(TooltipDraw::DrawItem) == 0x24, "DrawItem is 0x24 bytes");
static_assert(offsetof(TooltipDraw::DrawItem, type) == 0x18, "type at +0x18");
static_assert(offsetof(TooltipDraw::DrawItem, font) == 0x1A, "font at +0x1A");
static_assert(offsetof(TooltipDraw::DrawItem, mode) == 0x20, "mode at +0x20");
static_assert(offsetof(TooltipDraw::DrawItem, dirty) == 0x23, "dirty at +0x23");

/* the hook thunk of TooltipDraw::ShowForDialog (0x18808020: thiscall, self in ecx, ret 0, the bool in al), defined at the end
 * of GuiTooltipDraw.cpp */
bool CC_THISCALL S4R_TooltipDraw_ShowForDialog(TooltipWidget *self);

} /* namespace engine::guiengine */

#endif
