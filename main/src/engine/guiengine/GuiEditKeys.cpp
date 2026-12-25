/* GuiEditKeys.cpp - the helpers of the GuiEngine2 event procedure 0x18804B60 (see GuiEditKeys.hpp for the addresses).
 * Verified against the listing of GuiEngine2.dll. The character filter's jump tables were read from the DLL: the first
 * one (0x1880710C, index bytes at 0x18807114, indexed by ch - 0x21) sends the punctuation set "!\"#()*+,-./:;=?_" to the
 * punctuation test and every other character of 0x21..0x5F to the default; the second one (0x18807154, index bytes at
 * 0x1880715C, indexed by ch - 0xC4) accepts the seven umlauts and sharp s and no other character of 0xC4..0xFC. */
#include "engine/guiengine/GuiEditKeys.hpp"
#include "engine/guiengine/GuiDialogRecord.hpp"
#include "engine/guiengine/GuiEngineGlobals.hpp"
#include "engine/guiengine/GuiEngineLookup.hpp"
#include "engine/guiengine/GuiImports.hpp"

namespace engine::guiengine {

namespace {

/* the trace of the slider code when the record before a knob is not a slider track (0x1880B088) */
const char kNoTrackMessage[] = "GUI ENGINE: No previous control GUI_CNTRL_SLIDERAREA of GUI_CNTRL_SLIDER!";

/* the record kind of the slider track (the record before a knob) and of the knob */
const uint8_t kKindSliderArea = 0x10;
const uint8_t kKindSlider = 8;

/* the key the dialog procedures get: flags in the high word, control id in the low word */
int32_t KeyOf(const GuiControl *c)
{
    return static_cast<int32_t>((static_cast<uint32_t>(c->flags) << 16) + c->id);
}

/* DialogProcTable()[dialog->id](2, key, value) when the table entry is set (0x18806BE0 and 0x18806DA0 test it) */
void NotifySliderMoved(const GuiControl *c, int32_t value)
{
    GuiDialogCallback proc = DialogProcTable()[OwnerDialogOf(c)->id];
    if (proc != nullptr)
        proc(2, KeyOf(c), value);
}

/* The slider position of a knob: the x of its track plus the scaled width of the track minus the knob, where the scale is
 * the value. Original (0x18806BE0, 0x18806AF0, 0x18806DA0):
 *     fild   diff          ; diff = prev.w - knob.w
 *     fmul   [0x188091D8]  ; 0.01
 *     fimul  factor        ; the value (charCount or value)
 *     fadd   [0x188091D4]  ; 0.5
 *     call   _ftol         ; truncation toward zero, as static_cast does for these values
 * The x87 part is inline asm; the truncation is the cast, since every value here is an exact double. */
int32_t TruncScaledOffset(int32_t diff, int32_t factor)
{
    const float scale = *reinterpret_cast<const float *>(uintptr_t(0x188091D8));
    const float half = *reinterpret_cast<const float *>(uintptr_t(0x188091D4));
    double out;
    __asm__ volatile(
        "fildl %[diff]\n\t"
        "fmuls %[scale]\n\t"
        "fimull %[factor]\n\t"
        "fadds %[half]\n\t"
        "fstpl %[out]\n\t"
        : [out] "=m"(out)
        : [diff] "m"(diff), [scale] "m"(scale), [factor] "m"(factor), [half] "m"(half)
        : "memory");
    return static_cast<int32_t>(out);
}

/* knob x = track.x + the scaled width of the track minus the knob (the track is the record before the knob) */
void PlaceKnobOnTrack(GuiControl *knob, const GuiControl *track, int32_t factor)
{
    int32_t diff = static_cast<int32_t>(track->w) - static_cast<int32_t>(knob->w);
    knob->x = static_cast<uint16_t>(track->x + TruncScaledOffset(diff, factor));
}

/* the flags that exclude a knob from the moves: 1 selected, 4 disabled and 8 hidden (0xD: the ones of the moving code) */
bool IsMovingKnob(const GuiControl *c, uint8_t group)
{
    return c->type == kKindSlider && c->group == group && (c->flags & 0xD) == 0;
}

} /* namespace */

/* 0x18806A40 (cdecl, ctrl, ret 0). The original reads the dialog of ctrl and its group (ctrl+0x1C). It does not exclude ctrl. */
void GuiEditKeys::CopySliderValuesToCharCount(GuiControl *ctrl)
{
    GuiDialogRecord *dialog = OwnerDialogOf(ctrl);
    const uint8_t group = ctrl->group;
    const uint16_t count = dialog->controlCount;
    GuiControl *c = dialog->Controls();
    for (uint16_t i = 0; i < count; ++i, ++c) {
        if (c->type == kKindSlider && c->group == group && (c->flags & 0xC) == 0)
            c->charCount = static_cast<uint8_t>(c->value);
    }
}

/* 0x18806AF0 (cdecl, ctrl, ret 0). The original's loop exits at once when the dialog has no controls. */
void GuiEditKeys::RestoreSliderValuesFromCharCount(GuiControl *ctrl)
{
    GuiDialogRecord *dialog = OwnerDialogOf(ctrl);
    const uint8_t group = ctrl->group;
    const uint16_t count = dialog->controlCount;
    GuiControl *c = dialog->Controls();
    for (uint16_t i = 0; i < count; ++i, ++c) {
        if (c == ctrl || !IsMovingKnob(c, group))
            continue;
        c->dirty = 1;
        c->value = static_cast<int8_t>(c->charCount);
        GuiControl *track = c - 1;
        if (track->type != kKindSliderArea) {
            GUI_BBSupportTracePrintF(0, kNoTrackMessage);
            return;
        }
        PlaceKnobOnTrack(c, track, static_cast<int8_t>(c->charCount));
        track->dirty = 1;
    }
}

/* 0x18806BE0 (cdecl, ctrl, delta, ret 0). The original's loop runs while the delta is not zero and the last pass changed a
 * knob (its byte flag at [esp+0x28]). A knob the delta reaches with delta already zero ends the function (je 0x18806D8D). */
void GuiEditKeys::ShiftSliderValue(GuiControl *ctrl, int32_t delta)
{
    if (delta == 0)
        return;
    const int32_t step = delta < 0 ? -1 : 1;
    GuiDialogRecord *dialog = OwnerDialogOf(ctrl);
    const uint8_t group = ctrl->group;
    bool changed;
    do {
        changed = false;
        const uint16_t count = dialog->controlCount;
        GuiControl *c = dialog->Controls();
        for (uint16_t i = 0; i < count; ++i, ++c) {
            if (c->type != kKindSlider || c->group != group || c == ctrl || (c->flags & 0xD) != 0)
                continue;
            if (delta == 0)
                return;
            const int32_t next = static_cast<int32_t>(c->value) + step;
            if (next < 0 || next > 100)
                continue;
            c->dirty = 1;
            c->value = static_cast<int8_t>(next);
            delta -= step;
            changed = true;
            GuiControl *track = c - 1;
            if (track->type != kKindSliderArea) {
                GUI_BBSupportTracePrintF(0, kNoTrackMessage);
                return;
            }
            PlaceKnobOnTrack(c, track, c->value);
            NotifySliderMoved(c, c->value);
            track->dirty = 1;
        }
    } while (delta != 0 && changed);
}

/* 0x18806DA0 (cdecl, ctrl, ret 0). The sum of the other knobs excludes hidden and disabled ones (0xC) but not the
 * selected ones. The original's byte arithmetic: the new value is the old value plus the remainder, taken modulo 256; a
 * negative byte becomes 0 and a value above 100 becomes 100. */
void GuiEditKeys::NormalizeSliderGroup(GuiControl *ctrl)
{
    GuiDialogRecord *dialog = OwnerDialogOf(ctrl);
    const uint8_t group = ctrl->group;
    const uint16_t count = dialog->controlCount;
    int32_t others = 0;
    GuiControl *c = dialog->Controls();
    for (uint16_t i = 0; i < count; ++i, ++c) {
        if (c->type == kKindSlider && c->group == group && c != ctrl && (c->flags & 0xC) == 0)
            others += static_cast<int8_t>(c->value);
    }
    const int32_t remainder = 100 - static_cast<int32_t>(static_cast<int8_t>(ctrl->value)) - others;
    if (remainder == 0)
        return;
    int8_t value = static_cast<int8_t>(static_cast<uint8_t>(ctrl->value) + static_cast<uint8_t>(remainder));
    if (value < 0)
        value = 0;
    if (value > 100)
        value = 100;
    ctrl->value = value;
    PlaceKnobOnTrack(ctrl, ctrl - 1, value);
    NotifySliderMoved(ctrl, value);
}

/* 0x18806EB0 (cdecl, ctrl, bool in al). The original counts the knobs of the group in the whole dialog, ctrl included. */
bool GuiEditKeys::HasMovableSliderGroup(GuiControl *ctrl)
{
    if ((ctrl->flags & 1) != 0)
        return false;
    GuiDialogRecord *dialog = OwnerDialogOf(ctrl);
    const uint8_t group = ctrl->group;
    const uint16_t count = dialog->controlCount;
    int32_t knobs = 0;
    int32_t excluded = 0;
    GuiControl *c = dialog->Controls();
    for (uint16_t i = 0; i < count; ++i, ++c) {
        if (c->type == kKindSlider && c->group == group) {
            if ((c->flags & 0xD) != 0)
                ++excluded;
            ++knobs;
        }
    }
    return (knobs - excluded) > 2;
}

/* 0x18807060 (cdecl, ch, editFlags, bool in al). The original's order of the tests does not change the result: each
 * character is accepted by one of the bits below, and the sets are the jump tables of the listing (see the file comment). */
bool GuiEditKeys::IsAcceptedEditChar(int32_t ch, uint8_t editFlags)
{
    /* Digits (1) or Name (4) */
    if (ch >= '0' && ch <= '9' && (editFlags & 0x05) != 0)
        return true;
    /* Letters (2) or Name (4) */
    if (((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z')) && (editFlags & 0x06) != 0)
        return true;
    /* Name (4): '+', '_', '-' and space */
    if ((ch == '+' || ch == '_' || ch == '-' || ch == ' ') && (editFlags & 0x04) != 0)
        return true;
    /* Punctuation (8): the set of the first table, "!\"#()*+,-./:;=?_" */
    static const char kPunctuation[] = "!\"#()*+,-./:;=?_";
    if (ch > 0) {
        for (const char *p = kPunctuation; *p != '\0'; ++p) {
            if (ch == static_cast<unsigned char>(*p))
                return (editFlags & 0x08) != 0;
        }
    }
    /* Space (0x10) */
    if (ch == ' ' && (editFlags & 0x10) != 0)
        return true;
    /* Umlauts (0x20): the second table, 0xC4 0xD6 0xDC 0xDF 0xE4 0xF6 0xFC */
    switch (ch) {
    case 0xC4: case 0xD6: case 0xDC: case 0xDF: case 0xE4: case 0xF6: case 0xFC:
        return (editFlags & 0x20) != 0;
    default:
        return false;
    }
}

} /* namespace engine::guiengine */
