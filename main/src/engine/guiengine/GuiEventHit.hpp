/* GuiEventHit.hpp - the hit tests and the string edits that the GUI event procedure (0x18804B60) of GuiEngine2.dll uses:
 * 0x18805FF0, 0x188061E0, 0x18806260, 0x18806720 and 0x18806800 (image base 0x18800000). All five are cdecl and take no this.
 * The dialogs are the open slots 0..13 (OpenedDialog); a slot holds the dialog index + 1 of the set (0 = closed). */
#ifndef S4R_GUI_GUIEVENTHIT_HPP
#define S4R_GUI_GUIEVENTHIT_HPP

#include "engine/guiengine/GuiImports.hpp"
#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/guiengine/GuiControl.hpp"
#include "engine/guiengine/GuiDialogRecord.hpp"

namespace engine::guiengine {

struct GuiEventHit {
    /* 0x18805FF0 (cdecl, ret): FindControlAt(x, y, GuiControl **outCtrl, int32_t *outSlot, int32_t *outIndex) -> bool.
     * Zeroes the three outputs first. Walks the open slots 13 down to 0 and takes the first open dialog whose rectangle holds
     * (x, y). That dialog decides: when it has no controls or no visible control holds the point, the result is false and the
     * outputs stay zero. A control with flags & 0xC (disabled or hidden) is skipped. A slider area (kind 0x10) whose next
     * control is a slider (kind 7 or 8) returns that slider when the point is inside it, and the slider area otherwise; any
     * other kind 0x10 is skipped. A hit writes the control, its open slot and its index in the dialog (the index of the slider
     * area even when the slider is returned). */
    static bool FindControlAt(int32_t x, int32_t y, GuiControl **outCtrl, int32_t *outSlot, int32_t *outIndex);

    /* 0x188061E0 (cdecl, ret): FindOpenedDialogAt(x, y, GuiDialogRecord **outRecord) -> bool. Zeroes *outRecord first. Open
     * slots 13 down to 0, the first dialog whose rectangle holds (x, y) is returned. */
    static bool FindOpenedDialogAt(int32_t x, int32_t y, GuiDialogRecord **outRecord);

    /* 0x18806260 (cdecl, ret): OwnerMaskHit(x, y) -> bool. Open slots 0 up to 13, the first dialog whose rectangle holds (x, y)
     * decides. If its flags byte has bit 2 set the result is true without a lookup. Otherwise the owner image is looked up
     * (vtable slot 0 of the owner, key = ownerKey). No image: a trace, EndWriteToSurface(handle, id), false. Else the result is
     * the mask byte at image + 0xC + (y - top) * width + (x - left) being non-zero. */
    static bool OwnerMaskHit(int32_t x, int32_t y);

    /* 0x18806720 (cdecl, ret): RemoveCharAt(char *s, int32_t n) -> bool. Fails when n < 0 or n >= the multibyte length of s.
     * Otherwise s becomes s[0..n) followed by s after character n+1 when the length is greater than n+1, else by the scratch
     * text (OpenDialogBuffer). The buffer is 0x12C bytes of the frame. Writes the result back into s. */
    static bool RemoveCharAt(char *s, int32_t n);

    /* 0x18806800 (cdecl, ret): InsertCharAt(char *s, int32_t maxLen, int32_t n, int32_t c) -> bool. Fails when strlen(s) >= maxLen,
     * n < 0 or n > the multibyte length of s. Otherwise s becomes s[0..n) + c + (the rest of s from n when n < the length, else
     * the scratch text). Writes the result back into s. */
    static bool InsertCharAt(char *s, int32_t maxLen, int32_t n, int32_t c);

    /* the flags byte of a dialog record at +0x0E (guess: not a field of GuiDialogRecord yet; bit 2 = no owner mask test) */
    static uint8_t DialogFlags(const GuiDialogRecord *d);
};

} /* namespace engine::guiengine */

#endif
