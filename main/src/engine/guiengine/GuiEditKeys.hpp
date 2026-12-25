/* GuiEditKeys.hpp - helpers of the GuiEngine2 event procedure 0x18804B60 (edit field and keyboard handling, and the slider
 * groups that the same procedure moves): 0x18806A40, 0x18806AF0, 0x18806BE0, 0x18806DA0, 0x18806EB0 and 0x18807060 of
 * GuiEngine2.dll (image base 0x18800000). Each member names its original address, convention and arguments.
 * Names marked (guess) are not confirmed. */
#ifndef S4R_GUI_GUIEDITKEYS_HPP
#define S4R_GUI_GUIEDITKEYS_HPP

#include <stdint.h>
#include "engine/guiengine/GuiControl.hpp"

namespace engine::guiengine {

class GuiEditKeys {
public:
    /* 0x18806A40 (cdecl, ctrl, ret 0): for every slider knob (type 8) of the control's dialog in the same group that is not
     * hidden or disabled (flags & 0xC clear), charCount = value. The knobs are the saved copies that RestoreSliderValues reads.
     * The listing does not exclude ctrl itself. */
    static void CopySliderValuesToCharCount(GuiControl *ctrl);

    /* 0x18806AF0 (cdecl, ctrl, ret 0): the reverse copy. For every knob of the group except ctrl that is not selected, hidden
     * or disabled (flags & 0xD clear): dirty = 1, value = charCount, and the knob x is placed on its track (the record before
     * the knob, type 0x10) at prev.x + trunc(prev.w - knob.w) * 0.01 * charCount + 0.5). The track's dirty flag is set. When the
     * record before the knob is not a track, the trace "No previous control GUI_CNTRL_SLIDERAREA of GUI_CNTRL_SLIDER!" is
     * written (category 0) and the function returns at once. */
    static void RestoreSliderValuesFromCharCount(GuiControl *ctrl);

    /* 0x18806BE0 (cdecl, ctrl, delta, ret 0): moves the slider ctrl by delta steps of +1 or -1 (sign of delta) and takes the
     * steps from the other knobs of the group (type 8, same group, not ctrl, flags & 0xD clear): each knob whose new value
     * stays within 0..100 gets value += step, dirty = 1, the position update of RestoreSliderValuesFromCharCount (track
     * record check included), and the dialog procedure call 2 (key, value). The loop repeats while delta is not zero and
     * a knob changed in the last pass. delta == 0 returns at once. */
    static void ShiftSliderValue(GuiControl *ctrl, int32_t delta);

    /* 0x18806DA0 (cdecl, ctrl, ret 0): the value of ctrl becomes 100 minus the values of the other visible, enabled knobs of
     * the group (type 8, same group, not ctrl, flags & 0xC clear). The result is clamped to 0..100 (a negative sum sets 0).
     * When the value changes, the knob x is placed as in RestoreSliderValuesFromCharCount (no track check, no dirty flag),
     * and the dialog procedure is called with (2, key, value) when its table entry is set. Nothing happens when the
     * remainder is zero. */
    static void NormalizeSliderGroup(GuiControl *ctrl);

    /* 0x18806EB0 (cdecl, ctrl, returns bool in al): false when ctrl is selected (flags & 1). Otherwise true when the number of
     * knobs (type 8, same group, all of the dialog) minus the knobs with flags & 0xD set is greater than 2. */
    static bool HasMovableSliderGroup(GuiControl *ctrl);

    /* 0x18807060 (cdecl, ch, editFlags, returns bool in al): the edit field character filter. Accepted when a flag of
     * editFlags lists the character (EditFlags, the bits in the comment of EditFlags.hpp): digits with Digits or Name,
     * letters with Letters or Name, '+', '_', '-' and space with Name, the punctuation set with Punctuation, space with
     * Space, the German umlauts and sharp s with Umlauts. */
    static bool IsAcceptedEditChar(int32_t ch, uint8_t editFlags);
};

} /* namespace engine::guiengine */

#endif
