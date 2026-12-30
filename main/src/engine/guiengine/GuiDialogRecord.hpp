/* GuiDialogRecord.hpp - the header of one dialog inside the GuiEngine2 set; its controls follow at +0x10.
 * The set holds a dword offset per dialog at set + 0x10 + i * 4 (relative to the set base). */
#ifndef S4R_GUI_GUIDIALOGRECORD_HPP
#define S4R_GUI_GUIDIALOGRECORD_HPP

#include <stddef.h>
#include <stdint.h>
#include "engine/guiengine/GuiControl.hpp"

namespace engine::guiengine {

struct GuiDialogRecord {
    uint16_t id;            /* +0x00 record id, the index of the dialog procedure and of the open table */
    uint16_t x;             /* +0x02 dialog rectangle, left */
    uint16_t y;             /* +0x04 top */
    uint16_t w;             /* +0x06 width */
    uint16_t h;             /* +0x08 height */
    uint16_t ownerKey;      /* +0x0A key of the owner image of the dialog: passed to the owner's lookup (slot 0) by LockOwnerImage
                             * and EraseOwnerImage (guess: the owner image id) */
    uint16_t controlCount;  /* +0x0C */
    uint8_t flags;          /* +0x0E: bit 1 (0x02) makes the whole dialog rectangle a hit (0x18806260) */
    uint8_t pad0F;
    uint32_t controlData;   /* +0x10: the controls start here */

    GuiControl *Controls() { return reinterpret_cast<GuiControl *>(&controlData); }
};

static_assert(offsetof(GuiDialogRecord, x) == 0x02, "x at +0x02");
static_assert(offsetof(GuiDialogRecord, h) == 0x08, "h at +0x08");
static_assert(offsetof(GuiDialogRecord, flags) == 0x0E, "flags at +0x0E");
static_assert(offsetof(GuiDialogRecord, controlData) == 0x10, "controlData at +0x10");
static_assert(offsetof(GuiDialogRecord, controlCount) == 0x0C, "controlCount at +0x0C");

} /* namespace engine::guiengine */

#endif
