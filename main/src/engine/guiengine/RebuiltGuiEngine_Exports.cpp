/* GuiEngineExports.cpp - rebuilt exports of GuiEngine2.dll. Each body follows its listing (checked against the disassembly of
 * GuiEngine2.dll: ret N, argument order, stores, call order, return values). The offsets are in GuiControl.hpp and
 * GuiDialogRecord.hpp; the lookups are in GuiEngineLookup.hpp. Return values are the eax the callers read.
 * Unported callees stay at their addresses: 0x18806F30 (edit select), 0x18808020 (ext tooltip refresh). */
#include <string.h>
#include "engine/guiengine/RebuiltGuiEngine.hpp"
#include "engine/guiengine/GuiControl.hpp"
#include "engine/guiengine/GuiDialogRecord.hpp"
#include "engine/guiengine/GuiEngineGlobals.hpp"
#include "engine/guiengine/GuiEngineLookup.hpp"
#include "engine/guiengine/GuiImports.hpp"
#include "engine/guiengine/TextMetrics.hpp"
#include "engine/guiengine/TooltipWidget.hpp"

namespace engine::guiengine {

/* 0x18807840: mov eax, 0x78 */
uint32_t CC_STDCALL RebuiltGuiEngine::GetGuiInterfaceVersion(void)
{
    return 0x78;
}

/* 0x188028D0 (thiscall, ret 4): copies one byte from src to self, returns self */
void *CC_THISCALL RebuiltGuiEngine::CopyAssign(void *self, const void *src)
{
    *static_cast<uint8_t *>(self) = *static_cast<const uint8_t *>(src);
    return self;
}

/* 0x188028E0 (ret 0xC): the text of the control (its 300-byte pool slot), or null */
const char *CC_STDCALL RebuiltGuiEngine::GetText(void *, int32_t dialog, int32_t ctrl)
{
    GuiControl *c = FindControl(dialog, ctrl);
    if (c == nullptr || c->textSlot < 0)
        return nullptr;
    return TextPool() + static_cast<int32_t>(c->textSlot) * 300;
}

/* 0x18803320 (ret 0xC): the slider value for kinds 7 and 8, else -1 */
int32_t CC_STDCALL RebuiltGuiEngine::GetSliderPosition(void *, int32_t dialog, int32_t ctrl)
{
    GuiControl *c = FindControl(dialog, ctrl);
    if (c == nullptr || (c->type != 7 && c->type != 8))
        return -1;
    return static_cast<int32_t>(c->value);
}

/* 0x188035B0 (ret 0xC): writes left, top, right = x + w - 1, bottom = y + h - 1 of the dialog; false when there is no dialog */
bool CC_STDCALL RebuiltGuiEngine::GetDialogRect(void *, int32_t dialog, int32_t *rect)
{
    GuiDialogRecord *d = FindDialog(dialog);
    if (d == nullptr)
        return false;
    rect[0] = d->x;
    rect[1] = d->y;
    rect[2] = static_cast<int32_t>(d->w) + d->x - 1;
    rect[3] = static_cast<int32_t>(d->h) + d->y - 1;
    return true;
}

/* 0x188029B0 (ret 0x10): a font index >= 0x13 is refused; an unchanged font is accepted without a redraw */
bool CC_STDCALL RebuiltGuiEngine::SetFontTemplate(void *, int32_t dialog, int32_t ctrl, int32_t font)
{
    GuiControl *c = FindControl(dialog, ctrl);
    if (c == nullptr || font >= 0x13)
        return false;
    if (static_cast<uint32_t>(c->font) == static_cast<uint32_t>(font))
        return true;
    c->font = static_cast<uint8_t>(font);
    RedrawFlag() = 1;
    c->dirty = 1;
    return true;
}

/* 0x18802B30 (ret 0x14): each text id that is >= 0 is stored as a word; no redraw flag */
bool CC_STDCALL RebuiltGuiEngine::SetTooltipID(void *, int32_t dialog, int32_t ctrl, int32_t text, int32_t text2)
{
    GuiControl *c = FindControl(dialog, ctrl);
    if (c == nullptr)
        return false;
    if (text >= 0)
        c->tooltipId = static_cast<uint16_t>(text);
    if (text2 >= 0)
        c->tooltipId2 = static_cast<uint16_t>(text2);
    return true;
}

/* 0x18802D80 (ret 0x14): when both images are unchanged the call succeeds without a redraw; otherwise both are stored */
bool CC_STDCALL RebuiltGuiEngine::SetImages(void *, int32_t dialog, int32_t ctrl, int32_t image, int32_t image2)
{
    GuiControl *c = FindControl(dialog, ctrl);
    if (c == nullptr)
        return false;
    if (static_cast<uint32_t>(c->image) == static_cast<uint32_t>(image) &&
        static_cast<uint32_t>(c->image2) == static_cast<uint32_t>(image2))
        return true;
    c->image = static_cast<uint16_t>(image);
    RedrawFlag() = 1;
    c->image2 = static_cast<uint16_t>(image2);
    c->dirty = 1;
    return true;
}

/* 0x18802D00 (ret 0x10): sets the logo image and the value 0xF6; always redraws */
bool CC_STDCALL RebuiltGuiEngine::SetUserLogoImage(void *, int32_t dialog, int32_t ctrl, int32_t image)
{
    GuiControl *c = FindControl(dialog, ctrl);
    if (c == nullptr)
        return false;
    c->value = static_cast<int8_t>(0xF6);
    c->image = static_cast<uint16_t>(image);
    RedrawFlag() = 1;
    c->dirty = 1;
    return true;
}

/* 0x18803870 (ret 0x14): only for edit kinds 5 and 0x14. editMaxLen = min(maxLen, 0x73) (unsigned byte compare),
 * editFlags = flags. Both arguments are read with `mov al, [esp+0x18]`; the second read follows a `pop edi`, so it is one
 * slot higher than the first. */
bool CC_STDCALL RebuiltGuiEngine::SetEditProperties(void *, int32_t dialog, int32_t ctrl, uint8_t maxLen, EditFlags flags)
{
    GuiControl *c = FindControl(dialog, ctrl);
    if (c == nullptr || (c->type != 5 && c->type != 0x14))
        return false;
    c->editMaxLen = maxLen >= 0x73 ? 0x73 : maxLen;
    c->editFlags = flags;
    return true;
}

/* 0x18803920 (ret 0xC): stores the dialog index when it is in range; a false flag clears it to -1 */
void CC_STDCALL RebuiltGuiEngine::SetDlgToIgnore(void *, int32_t dialog, bool ignore)
{
    uint8_t *set = GuiSetBase();
    if (set == nullptr || GuiHandle() == nullptr || GuiOwner() == nullptr)
        return;
    int32_t count = *reinterpret_cast<int32_t *>(set + 4);
    if (dialog >= count || dialog < 0)
        return;
    DialogToIgnore() = dialog;
    if (!ignore)
        DialogToIgnore() = -1;
}

/* 0x188079D0 (ret 8): stores !enable in the event input flag */
void CC_STDCALL RebuiltGuiEngine::EnableEventInput(void *, bool enable)
{
    EventInputFlag() = enable ? 0 : 1;
}

/* 0x188079F0 (ret 8): `ret 8` only, the listing has no body */
void CC_STDCALL RebuiltGuiEngine::EnableShortcuts(void *, bool)
{
}

/* 0x188026C0 (ret 0x10): text of a control. Kind 0x15 keeps the text pointer; other kinds copy into a 300-byte slot of the
 * text pool. An equal text returns true at once; an empty text frees the slot (kinds 5 and 0x14 keep it). */
bool CC_STDCALL RebuiltGuiEngine::SetText(void *, int32_t dialog, int32_t ctrl, const char *text)
{
    if (GuiSetBase() == nullptr || GuiHandle() == nullptr || GuiOwner() == nullptr || text == nullptr)
        return false;
    GuiControl *c = FindControl(dialog, ctrl);
    if (c == nullptr)
        return false;
    size_t len = strlen(text);
    if (c->type == 0x15) {
        c->text = len == 0 ? 0 : static_cast<uint32_t>(reinterpret_cast<uintptr_t>(text));
        c->dirty = 1;
        RedrawFlag() = 1;
        return true;
    }
    bool fresh = false;
    if (c->textSlot < 0) {
        int slot = 0;
        while (slot < 0x50 && TextSlotUsed()[slot] != 0)
            ++slot;
        if (slot >= 0x50)
            return false;
        c->textSlot = static_cast<int8_t>(slot);
        TextSlotUsed()[slot] = 1;
        fresh = true;
    }
    char *dst = TextPool() + static_cast<int32_t>(c->textSlot) * 300;
    if (len != 0) {
        if (GUI_mbscmp(dst, text) == 0)
            return true;
        size_t n = len < 0x12B ? len : 0x12B;
        GUI_strncpy(dst, text, n);
        RedrawFlag() = 1;
        dst[n] = 0;
        c->dirty = 1;
        return true;
    }
    if (!fresh && GUI_mbscmp(dst, text) == 0)
        return true;
    dst[0] = 0;
    if (c->type == 5 || c->type == 0x14) {
        if (!fresh) {
            RedrawFlag() = 1;
            c->dirty = 1;
        }
        return true;
    }
    TextSlotUsed()[c->textSlot] = 0;
    c->textSlot = -1;
    if (!fresh) {
        RedrawFlag() = 1;
        c->dirty = 1;
    }
    return true;
}

/* 0x18802970 (ret 8): plain tooltip text */
bool CC_STDCALL RebuiltGuiEngine::SetTooltip(void *, const char *text)
{
    if (GuiSetBase() == nullptr || GuiHandle() == nullptr || GuiOwner() == nullptr || text == nullptr)
        return false;
    PlainTooltip().SetText(text);
    return true;
}

/* 0x18802A40 (ret 8): ext tooltip text */
bool CC_STDCALL RebuiltGuiEngine::SetTooltipExt(void *, const char *text)
{
    if (GuiSetBase() == nullptr || GuiHandle() == nullptr || GuiOwner() == nullptr || text == nullptr)
        return false;
    ExtTooltip().SetText(text);
    return true;
}

/* 0x18802A80 (ret 8): disabling hides the ext tooltip surface when there is one (and clears its dialog id); the active flag is
 * stored; enabling with an owner control notifies the owner's dialog (event 9, the second text id as param), stores the owner's
 * dialog id and refreshes the ext tooltip through 0x18808020 (unported: called by address). */
void CC_STDCALL RebuiltGuiEngine::EnableTooltipsExt(void *, bool enable)
{
    TooltipWidget &ext = ExtTooltip();
    if (ext.hasSurface != 0 && !enable) {
        ext.dialogId = -1;
        ext.ReleaseSurface();
    }
    ext.active = enable ? 1 : 0;
    if (!enable || TooltipOwner() == nullptr)
        return;
    GuiControl *owner = TooltipOwner();
    int32_t key = static_cast<int32_t>((static_cast<uint32_t>(owner->flags) << 16) + owner->id);
    DialogProcTable()[OwnerDialogOf(owner)->id](9, key, static_cast<int32_t>(static_cast<int16_t>(owner->tooltipId2)));
    ext.dialogId = OwnerDialogOf(TooltipOwner())->id;
    reinterpret_cast<bool(CC_THISCALL *)(void *)>(uintptr_t(0x18808020))(&ext);
}

/* 0x18802BC0 (ret 0x10): the status callback (if set) decides the state, then flag 4 is set to !state; without a callback
 * flag 4 is set to !enable. */
bool CC_STDCALL RebuiltGuiEngine::EnableControl(void *, int32_t dialog, int32_t ctrl, bool enable)
{
    if (GuiSetBase() == nullptr || GuiHandle() == nullptr || GuiOwner() == nullptr)
        return false;
    GuiControl *c = FindControl(dialog, ctrl);
    if (c == nullptr)
        return false;
    GuiStatusCallback status = StatusCallback();
    if (status != nullptr) {
        bool state = status(dialog, c->id, c->type, enable ? 1 : 0, 8);
        return c->SetFlag(4, !state);
    }
    return c->SetFlag(4, !enable);
}

/* 0x18802C80 (ret 0x10): visibility is flag 8 (set when hidden) */
bool CC_STDCALL RebuiltGuiEngine::SetControlVisibility(void *, int32_t dialog, int32_t ctrl, bool visible)
{
    if (GuiSetBase() == nullptr || GuiHandle() == nullptr || GuiOwner() == nullptr)
        return false;
    GuiControl *c = FindControl(dialog, ctrl);
    if (c == nullptr)
        return false;
    return c->SetFlag(8, !visible);
}

/* 0x188033A0 (ret 0x10): selects or deselects a control. Nothing to do when its state already matches `select`. Radio kind 2
 * (only when selecting) and kind 3 (always) go through SelectRadio, kind 1 sets flag 1, kinds 0 and 0xD call the dialog
 * procedure (event 3) when selected, edit kinds 5 and 0x14 call 0x18806F30 (unported) with 0xF00000. */
bool CC_STDCALL RebuiltGuiEngine::SelectControl(void *, int32_t dialog, int32_t ctrl, bool select)
{
    if (GuiSetBase() == nullptr || GuiHandle() == nullptr || GuiOwner() == nullptr)
        return false;
    GuiControl *c = FindControl(dialog, ctrl);
    if (c == nullptr)
        return false;
    bool isSelected = (c->flags & 1) != 0;
    if (isSelected == select)
        return true;
    if (c->type == 2 && select) {
        c->SelectRadio();
        return true;
    }
    if (c->type == 3) {
        c->SelectRadio();
        return true;
    }
    if (c->type == 1) {
        c->SetFlag(1, select);
        return true;
    }
    if ((c->type == 0 || c->type == 0xD) && select) {
        GuiDialogCallback proc = DialogProcTable()[OwnerDialogOf(c)->id];
        if (proc != nullptr) {
            int32_t key = static_cast<int32_t>((static_cast<uint32_t>(c->flags) << 16) + c->id);
            proc(3, key, 0);
        }
        return true;
    }
    if ((c->type == 5 || c->type == 0x14) && select) {
        EditControl() = c;
        reinterpret_cast<void(CC_CDECL *)(GuiControl *, uint32_t)>(uintptr_t(0x18806F30))(c, 0xF00000);
    }
    return true;
}

/* 0x188034F0 (ret 0xC): clears flag 1 of every control of the dialog with the same radio group as the control (the control itself
 * too) */
bool CC_STDCALL RebuiltGuiEngine::ResetRadioGroup(void *, int32_t dialog, int32_t ctrl)
{
    if (GuiSetBase() == nullptr || GuiHandle() == nullptr || GuiOwner() == nullptr)
        return false;
    GuiControl *c = FindControl(dialog, ctrl);
    if (c == nullptr)
        return false;
    GuiDialogRecord *d = OwnerDialogOf(c);
    GuiControl *x = d->Controls();
    for (uint16_t i = 0; i < d->controlCount; ++i, ++x) {
        if ((x->flags & 1) != 0 && x->group == c->group)
            x->SetFlag(1, false);
    }
    return true;
}

/* 0x188031E0 (ret 0x10): slider value 0..100 of a control (kind 7 or 8). The knob follows the previous control (kind 0x10, the
 * slider area): moved = (int)((prev.w - w) * 0.01 * value + 0.5), x = prev.x + moved, prev.dirty = 1. The constants are
 * 0.01f and 0.5f (verified); the x87 code runs in double precision (Windows default), so double is used here. */
bool CC_STDCALL RebuiltGuiEngine::SetSliderPosition(void *, int32_t dialog, int32_t ctrl, int32_t value)
{
    if (GuiSetBase() == nullptr || GuiHandle() == nullptr || GuiOwner() == nullptr)
        return false;
    GuiControl *c = FindControl(dialog, ctrl);
    if (c == nullptr || value < 0 || value > 0x64)
        return false;
    GuiControl *focus = FocusedControl();
    if (c->type == 8 && focus != nullptr && focus->group == c->group)
        return false;
    if ((c->flags & 1) != 0) {
        c->flags = static_cast<uint8_t>(c->flags & 0xFE);
        focus = FocusedControl();
    }
    if (c->type == 7 && focus != nullptr && focus == c)
        return false;
    if (c->value == value)
        return true;
    c->value = static_cast<int8_t>(value);
    RedrawFlag() = 1;
    c->dirty = 1;
    if (c->type != 7 && c->type != 8)
        return true;
    GuiControl *prev = c - 1;
    if (prev->type != 0x10) {
        GUI_BBSupportTracePrintF(0, "GUI ENGINE: No previous control GUI_CNTRL_SLIDERAREA of GUI_CNTRL_SLIDER!");
        return false;
    }
    double t = static_cast<double>(static_cast<int32_t>(prev->w) - static_cast<int32_t>(c->w)) * 0.01f;
    t = t * static_cast<double>(c->value);
    t = t + 0.5f;
    int32_t moved = static_cast<int32_t>(t);
    c->x = static_cast<uint16_t>(static_cast<int32_t>(prev->x) + moved);
    prev->dirty = 1;
    return true;
}

/* 0x18803710 (ret 0xC): where to wrap the control's text: -1 when it fits the control width (w - 4) or on failure, else
 * the index of the last character that still fits (guess from the loop). After the full measure a zero-char measure
 * follows (its width is not used); then characters are added while their width fits. At most 0xFB are tried. */
int32_t CC_STDCALL RebuiltGuiEngine::GetWrapPosition(void *, int32_t dialog, int32_t ctrl)
{
    if (GuiSetBase() == nullptr || GuiHandle() == nullptr || GuiOwner() == nullptr)
        return -1;
    GuiControl *c = FindControl(dialog, ctrl);
    if (c == nullptr || c->textSlot < 0)
        return -1;
    char *text = TextPool() + static_cast<int32_t>(c->textSlot) * 300;
    if (text[0] == 0)
        return -1;
    SIZE size = {0, 0};
    if (!TextMetrics::Measure(c->font, text, &size, 0, -1))
        return -1;
    int32_t limit = static_cast<int32_t>(c->w) - 4;
    if (size.cx <= limit)
        return -1;
    TextMetrics::Measure(c->font, text, &size, 0, 0);
    int32_t lines = 0;
    int32_t left = 0xFB;
    if (size.cx > limit)
        return lines - 1;
    for (;;) {
        if (--left < 0)
            break;
        ++lines;
        TextMetrics::Measure(c->font, text, &size, 0, lines);
        if (size.cx <= limit)
            continue;
        break;
    }
    if (left <= 0)
        return -1;
    return lines - 1;
}

} /* namespace engine::guiengine */
