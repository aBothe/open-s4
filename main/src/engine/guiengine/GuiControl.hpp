/* GuiControl.hpp - one control record of a GuiEngine2 dialog (0x24 bytes), at dialog + 0x10 + i * 0x24.
 * Offsets from the listing of GuiEngine2.dll (image base 0x18800000). Names marked (guess) are not confirmed. */
#ifndef S4R_GUI_GUICONTROL_HPP
#define S4R_GUI_GUICONTROL_HPP

#include <stddef.h>
#include <stdint.h>
#include "engine/guiengine/EditFlags.hpp"

namespace engine::guiengine {

struct GuiControl {
    uint16_t x;            /* +0x00 (guess: position of the knob; SetSliderPosition writes it, 0x18806F30 adds it to the dialog x) */
    uint16_t y;            /* +0x02 (guess: top) */
    uint16_t w;            /* +0x04 width (SetSliderPosition: track width minus knob width; GetWrapPosition: text limit w - 4) */
    uint16_t h;            /* +0x06 (guess: height) */
    uint16_t image;        /* +0x08 first image id (SetImages, SetUserLogoImage) */
    uint16_t id;           /* +0x0A control id, the search key of every lookup */
    uint8_t editMaxLen;    /* +0x0C edit field: clamped length (SetEditProperties, max 0x73) */
    EditFlags editFlags;   /* +0x0D edit field: accepted characters and password display (SetEditProperties) */
    uint16_t image2;       /* +0x0E second image id */
    uint32_t text;         /* +0x10 text pointer of kind 0x15 (SetText) */
    uint16_t tooltipId;    /* +0x14 text id of the tooltip (SetTooltipID) */
    uint16_t tooltipId2;   /* +0x16 second text id (SetTooltipID) */
    uint8_t type;          /* +0x18 control kind: 1, 2 and 3 select, 5 / 0x14 edit, 7 / 8 slider, 9 owner image, 0x10 slider area */
    int8_t textSlot;       /* +0x19 index of the 300-byte text slot, -1 when none */
    uint8_t font;          /* +0x1A font template index, < 0x13 (SetFontTemplate) */
    uint8_t flags;         /* +0x1B masks used by SetFlag: 1 selected, 2 (refused by some kinds), 4 disabled (EnableControl),
                            * 8 hidden (SetControlVisibility), 0x40 pending, 0x80 (no notification) */
    uint8_t group;         /* +0x1C radio group */
    uint8_t pad1D;
    int8_t value;          /* +0x1E slider value (GetSliderPosition); also set to 0xF6 by SetUserLogoImage */
    uint8_t dialogIndex;   /* +0x1F index of the dialog the control belongs to (its dialog record) */
    uint8_t pad20;         /* +0x20 */
    uint8_t charCount;     /* +0x21 number of characters of the text (WrapText, MeasureCharWidths write the width table for them) */
    uint8_t wrapSkip;      /* +0x22 characters skipped at the start of the visible text (WrapText); cleared by SetFlag(0x40) */
    uint8_t dirty;         /* +0x23 set when the control must be redrawn */

    /* 0x18806380 (cdecl, ctrl, mask, on): sets or clears `mask` in flags. False when the state does not change or the kind
     * refuses the mask (mask 2: kinds 4, 6, 14, 15, 16 and every kind above 0x13). Otherwise it notifies the dialog procedure. */
    bool SetFlag(uint8_t mask, bool on);
    /* 0x18806500 (cdecl, ctrl): selects a radio control: clears the other radio controls of the group, sets bit 1 */
    bool SelectRadio();
    /* 0x18806600 (cdecl, the control, ret 0): the width of each character of the text slot, in the table at 0x188115C4 */
    void MeasureCharWidths();
    /* 0x18806910 (cdecl, the control and the mode, ret 0): sets wrapSkip from the text width (mode 1 wraps, mode 2 counts) */
    void WrapText(int32_t mode);
    /* 0x18806F30 (cdecl, the control and the x position, ret 0; returns true): places the caret of an edit field at x (guess):
     * measures the characters, sets charCount, the flags 0x40 and 0x80, dirty, and wraps the text (WrapText 0 and 1). */
    bool SetEditCaret(int32_t x);
};

static_assert(sizeof(GuiControl) == 0x24, "GuiControl is 0x24 bytes");
static_assert(offsetof(GuiControl, id) == 0x0A, "id at +0x0A");
static_assert(offsetof(GuiControl, editMaxLen) == 0x0C, "editMaxLen at +0x0C");
static_assert(offsetof(GuiControl, editFlags) == 0x0D, "editFlags at +0x0D");
static_assert(offsetof(GuiControl, image2) == 0x0E, "image2 at +0x0E");
static_assert(offsetof(GuiControl, tooltipId) == 0x14, "tooltipId at +0x14");
static_assert(offsetof(GuiControl, tooltipId2) == 0x16, "tooltipId2 at +0x16");
static_assert(offsetof(GuiControl, type) == 0x18, "type at +0x18");
static_assert(offsetof(GuiControl, textSlot) == 0x19, "textSlot at +0x19");
static_assert(offsetof(GuiControl, font) == 0x1A, "font at +0x1A");
static_assert(offsetof(GuiControl, flags) == 0x1B, "flags at +0x1B");
static_assert(offsetof(GuiControl, group) == 0x1C, "group at +0x1C");
static_assert(offsetof(GuiControl, value) == 0x1E, "value at +0x1E");
static_assert(offsetof(GuiControl, dialogIndex) == 0x1F, "dialogIndex at +0x1F");
static_assert(offsetof(GuiControl, charCount) == 0x21, "charCount at +0x21");
static_assert(offsetof(GuiControl, wrapSkip) == 0x22, "wrapSkip at +0x22");
static_assert(offsetof(GuiControl, dirty) == 0x23, "dirty at +0x23");

} /* namespace engine::guiengine */

#endif
