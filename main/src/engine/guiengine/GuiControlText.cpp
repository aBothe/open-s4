/* GuiControlText.cpp - the text helpers of a GuiEngine2 control: MeasureCharWidths (0x18806600) and WrapText (0x18806910).
 * Both are cdecl with the control as the first argument (no return value); the thunks at the bottom are the hook entries.
 * Checked against the listing: the call order, the stack arguments of TextMetrics::Measure, the width table at 0x188115C4 and
 * the byte stores of wrapSkip. */
#include "engine/WinApi.hpp"
#include <stdint.h>
#include "engine/guiengine/GuiControl.hpp"
#include "engine/guiengine/GuiEngineGlobals.hpp"
#include "engine/guiengine/GuiEngineLookup.hpp"
#include "engine/guiengine/GuiImports.hpp"
#include "engine/guiengine/TextMetrics.hpp"

namespace engine::guiengine {

/* 0x18806600 (cdecl, one argument): the text slot of the control holds `len` characters (_mbstrlen). A memory DC gets the
 * control's font; each character is copied (_mbsncpy, _mbsninc) and measured alone; its width goes to the table 0x188115C4.
 * When editFlags has Password the measured string is the star at 0x188091E4 instead. A negative text slot
 * returns at once; no DC returns after a trace. */
void GuiControl::MeasureCharWidths()
{
    if (textSlot < 0)
        return;
    const char *text = TextPool + textSlot * kTextSlotBytes;
    int32_t len = static_cast<int32_t>(GUI_mbstrlen(text));
    if (len < 1)
        return;
    HDC hdc = engine::winapi::gdi32::CreateCompatibleDC(nullptr);
    if (hdc == nullptr) {
        GUI_BBSupportTracePrintF(0, "GUI ENGINE: No DC available!");
        return;
    }
    HGDIOBJ oldFont = engine::winapi::gdi32::SelectObject(hdc, static_cast<HGDIOBJ>(FontHandles[font]));
    int32_t *out = CharWidths;
    const char *cursor = text;
    for (int32_t remaining = len; remaining > 0; --remaining) {
        char one[4] = {0, 0, 0, 0};
        GUI_mbsncpy(one, cursor, 1);
        cursor = GUI_mbsninc(cursor, 1);
        SIZE size = {0, 0};
        if ((editFlags & EditFlags::Password) != EditFlags::None)
            engine::winapi::gdi32::GetTextExtentPoint32A(hdc, "*", 1, &size);
        else
            engine::winapi::gdi32::GetTextExtentPoint32A(hdc, one, 1, &size);
        *out++ = size.cx;
    }
    engine::winapi::gdi32::SelectObject(hdc, oldFont);
    engine::winapi::gdi32::DeleteDC(hdc);
}

/* 0x18806910 (cdecl, the control and a mode, ret 0). Measures the text with TextMetrics::Measure (skip = wrapSkip,
 * maxChars = charCount - wrapSkip) and compares the width with w - 30:
 *   - width > w - 30 and mode 1: counts the trailing characters (from charCount down) that fit back to 30 and adds the
 *     count to wrapSkip;
 *   - width < 30 and mode 0: counts the characters from wrapSkip that fit up to w - 30 and subtracts the count from wrapSkip;
 *   - otherwise, mode 2 only: counts the characters from charCount down while the remaining width stays positive, and sets
 *     wrapSkip = length of the text - that count (one byte). Other modes change nothing. */
void GuiControl::WrapText(int32_t mode)
{
    const char *text = TextPool + textSlot * kTextSlotBytes;
    SIZE size = {0, 0};
    int32_t skip = wrapSkip;
    TextMetrics::Measure(static_cast<int32_t>(font), text, &size, skip, static_cast<int32_t>(charCount) - skip);

    int32_t width = size.cx;
    int32_t maxWidth = static_cast<int32_t>(w) - 30;
    int32_t *table = CharWidths;

    if (width > maxWidth && mode == 1) {
        int32_t dl = 0;
        if (width > 30) {
            int32_t i = charCount;
            do {
                if (i <= 0)
                    break;
                width -= table[i - 1];
                ++dl;
                --i;
            } while (width > 30);
        }
        wrapSkip = static_cast<uint8_t>(wrapSkip + dl);
        return;
    }

    if (width < 30 && mode == 0) {
        int32_t dl = 0;
        if (width < maxWidth) {
            int32_t ebp = wrapSkip;
            for (;;) {
                if (ebp <= 0)
                    break;
                if (static_cast<int32_t>(charCount) - dl <= 0)
                    break;
                ++dl;
                --ebp;
                width += table[static_cast<int32_t>(charCount) - dl];
                if (!(width < maxWidth))
                    break;
            }
        }
        wrapSkip = static_cast<uint8_t>(wrapSkip - dl);
        return;
    }

    if (mode != 2)
        return;
    int32_t count = 0;
    if (maxWidth > 0) {
        int32_t remainingWidth = maxWidth;
        int32_t i = charCount;
        for (;;) {
            if (i <= 0)
                break;
            ++count;
            remainingWidth -= table[i - 1];
            --i;
            if (!(remainingWidth > 0))
                break;
        }
    }
    size_t len = GUI_mbstrlen(text);
    wrapSkip = static_cast<uint8_t>(static_cast<int32_t>(len) - count);
}

/* 0x18806F30 (cdecl, the control and the x position, ret 0; returns true). The listing, in order:
 *   MeasureCharWidths(); the visible text starts at wrapSkip characters; charCount = wrapSkip; textLeft = record->x + x + 2;
 *   when the visible text is not empty and x > textLeft, charCount grows by one for each character whose width fits (x > textLeft);
 *   when charCount != 0: textLeft -= (width of the last counted character) / 2, and charCount-- when x < textLeft;
 *   SetFlag(0x40, true); EditCaretState = 3; SetFlag(0x80, true); dirty = 1;
 *   with baseX = record->x + x + 2 (the control's x, not the argument): WrapText(0) when x < baseX + 30; WrapText(1) when
 *   x > w + baseX - 32. */
bool GuiControl::SetEditCaret(int32_t x)
{
    MeasureCharWidths();
    GuiDialogRecord *rec = OwnerDialogOf(this);
    const char *text = TextPool + textSlot * kTextSlotBytes;
    const char *visible = GUI_mbsninc(text, wrapSkip);
    int32_t visLen = static_cast<int32_t>(GUI_mbstrlen(visible));
    charCount = wrapSkip;
    int32_t textLeft = static_cast<int32_t>(rec->x) + static_cast<int32_t>(this->x) + 2;
    if (visLen > 0 && x > textLeft) {
        const int32_t *p = CharWidths + wrapSkip;
        for (int32_t k = 0; k < visLen; ++k) {
            if (!(x > textLeft))
                break;
            ++charCount;
            textLeft += *p++;
        }
    }
    if (charCount != 0) {
        int32_t half = CharWidths[charCount - 1] / 2;
        textLeft -= half;
        if (x < textLeft)
            --charCount;
    }
    SetFlag(0x40, true);
    EditCaretState = 3;
    SetFlag(0x80, true);
    dirty = 1;

    int32_t baseX = static_cast<int32_t>(rec->x) + static_cast<int32_t>(this->x) + 2;
    if (x < baseX + 30)
        WrapText(0);
    if (x > static_cast<int32_t>(w) + baseX - 32)
        WrapText(1);
    return true;
}

} /* namespace engine::guiengine */

/* hook thunks: the original entries are __cdecl with the control as the first argument */
void CC_CDECL GuiControl_MeasureCharWidths(engine::guiengine::GuiControl *c)
{
    c->MeasureCharWidths();
}

void CC_CDECL GuiControl_WrapText(engine::guiengine::GuiControl *c, int32_t mode)
{
    c->WrapText(mode);
}

bool CC_CDECL GuiControl_SetEditCaret(engine::guiengine::GuiControl *c, int32_t x)
{
    return c->SetEditCaret(x);
}
