/* GuiEngineDialogs.cpp - ported dialog functions of GuiEngine2.dll, checked against the disassembly (ret N, argument order,
 * stores, call order, return values). Hooked callees are called by name; unported callees stay at their addresses:
 * 0x18801000 (startup), 0x18803C70 (render dialogs), 0x18804B60 (event proc). */
#include "engine/WinApi.hpp"
#include "engine/guiengine/RebuiltGuiEngine.hpp"
#include "engine/guiengine/GuiControl.hpp"
#include "engine/guiengine/GuiDialogRecord.hpp"
#include "engine/guiengine/GuiEngineGlobals.hpp"
#include "engine/guiengine/GuiEngineLookup.hpp"
#include "engine/guiengine/GuiImports.hpp"
#include "engine/guiengine/GuiSurfaceDescription.hpp"
#include "engine/guiengine/TooltipWidget.hpp"

namespace engine::guiengine {

namespace {

typedef void (CC_CDECL *RenderDialogsFn)(int32_t dialog);
typedef void (CC_CDECL *StartupFn)(void);
typedef bool (CC_STDCALL *GuiEventProcFn)(void *event);

RenderDialogsFn OriginalRenderDialogs() { return reinterpret_cast<RenderDialogsFn>(uintptr_t(0x18803C70)); }
StartupFn OriginalStartup() { return reinterpret_cast<StartupFn>(uintptr_t(0x18801000)); }
GuiEventProcFn OriginalEventProc() { return reinterpret_cast<GuiEventProcFn>(uintptr_t(0x18804B60)); }

/* 0x18807860 helper: when a cached control belongs to the record with `recordId`, forget it */
void ForgetCachedControl(int32_t i, uint8_t *set, uint16_t recordId)
{
    GuiControl *c = CachedControl(i);
    if (c == nullptr)
        return;
    uint8_t *record = set + *reinterpret_cast<int32_t *>(set + 0x10 + c->dialogIndex * 4);
    if (*reinterpret_cast<uint16_t *>(record) == recordId)
        CachedControl(i) = nullptr;
}

/* 0x188039F0 helper: the control status callback, called with phase 3 (loop A) or 1 (loop B) for each control. The listing
 * skips the call when the dialog is the one to ignore; the result feeds flag 4 of the control through SetFlag. */
void NotifyCtrlStatus(int32_t dialog, GuiControl *c, int32_t phase)
{
    GuiStatusCallback callback = StatusCallback();
    if (callback == nullptr || dialog == DialogToIgnore())
        return;
    bool flag = (c->flags & 4) == 0;
    bool result = callback(dialog, c->id, c->type, flag ? 1 : 0, phase);
    c->SetFlag(4, !result);
}

/* Clamp used by InitShadeTables: only the upper bound is clamped (the listing compares signed with jle) */
int32_t ClampUpper255(int32_t v)
{
    return v > 0xff ? 0xff : v;
}

} /* namespace */

/* 0x18807220 (thiscall, no args): ??0IGuiEngine: clears the font handles and the globals, sets the event input off, then
 * runs the unported startup at 0x18801000. Returns this. */
void *CC_THISCALL RebuiltGuiEngine::ctor(void *self)
{
    for (int32_t i = 0; i < 0x13; ++i)
        FontHandles()[i] = nullptr;
    GuiOwner() = nullptr;
    GuiSetBase() = nullptr;
    GuiHandle() = nullptr;
    CachedControl(2) = nullptr;
    CachedControl(1) = nullptr;
    CachedControl(0) = nullptr;
    CachedControl(3) = nullptr;
    StatusCallback() = nullptr;
    EventInputFlag() = 1;
    OriginalStartup()();
    return self;
}

/* 0x18807270 (thiscall): ??1IGuiEngine: deletes the font handles, clears the globals, sets the event input off */
void CC_THISCALL RebuiltGuiEngine::dtor(void *)
{
    for (int32_t i = 0; i < 0x13; ++i) {
        void *font = FontHandles()[i];
        if (font != nullptr)
            engine::winapi::gdi32::DeleteObject(font);
    }
    GuiOwner() = nullptr;
    GuiSetBase() = nullptr;
    GuiHandle() = nullptr;
    CachedControl(2) = nullptr;
    CachedControl(1) = nullptr;
    CachedControl(0) = nullptr;
    CachedControl(3) = nullptr;
    StatusCallback() = nullptr;
    EventInputFlag() = 1;
}

/* 0x188072D0 (thiscall, no args): builds the two shade tables of 16 colours each. Entry i of the first table is
 * ConvertRgbToHicol(r, g, b) with t = i * 0.08 + 1: r = (int)(t * 150), g = (int)(t * 4), b = (int)(t * 12), each clamped
 * to 0xFF on the upper side only; the second table starts from (10, 150, 3) with r = t * 10, g = t * 150, b = t * 3. Each
 * entry uses the channels computed in the previous step. Then three fixed colours (verified constants). */
void CC_THISCALL RebuiltGuiEngine::InitShadeTables(void *)
{
    int32_t r = 0x96, g = 4, b = 0xc;
    int32_t counter = 0;
    for (uint16_t *entry = ShadeTableA(); entry < ShadeTableB(); ++entry, ++counter) {
        *entry = GUI_ConvertRgbToHicol(r, g, b);
        double t = static_cast<double>(counter) * 0.08f + 1.0;
        r = ClampUpper255(static_cast<int32_t>(t * 150.0));
        g = ClampUpper255(static_cast<int32_t>(t * 4.0));
        b = ClampUpper255(static_cast<int32_t>(t * 12.0));
    }

    r = 10;
    g = 0x96;
    b = 3;
    counter = 0;
    for (uint16_t *entry = ShadeTableB(); entry < ShadeTableEnd(); ++entry, ++counter) {
        *entry = GUI_ConvertRgbToHicol(r, g, b);
        double t = static_cast<double>(counter) * 0.08f + 1.0;
        r = ClampUpper255(static_cast<int32_t>(t * 10.0));
        g = ClampUpper255(static_cast<int32_t>(t * 150.0));
        b = ClampUpper255(static_cast<int32_t>(t * 3.0));
    }

    ShadeColourA() = GUI_ConvertRgbToHicol(199, 178, 111);
    ShadeColourB() = GUI_ConvertRgbToHicol(50, 41, 45);
    ShadeColourC() = GUI_ConvertRgbToHicol(50, 50, 50);
}

/* 0x18803630 (ret 0x18): SetDialogRect(dialog, left, top, right, bottom): stores x = left, y = top, w = right - left + 1,
 * h = bottom - top + 1 in the dialog record, then moves its gfx surface to (left, top). Always true after the move. */
bool CC_STDCALL RebuiltGuiEngine::SetDialogRect(void *, int32_t dialog, int32_t left, int32_t top, int32_t right, int32_t bottom)
{
    GuiDialogRecord *d = FindDialog(dialog);
    if (d == nullptr)
        return false;
    d->x = static_cast<uint16_t>(left);
    d->w = static_cast<uint16_t>(right - left + 1);
    d->y = static_cast<uint16_t>(top);
    d->h = static_cast<uint16_t>(bottom - top + 1);
    GUI_SetGuiSurfacePosition(GuiHandle(), d->id, left, top);
    return true;
}

/* 0x188036B0 (ret 0x10): MoveDialog(dialog, x, y): stores x and y in the record, then returns the result of the gfx move */
bool CC_STDCALL RebuiltGuiEngine::MoveDialog(void *, int32_t dialog, int32_t x, int32_t y)
{
    GuiDialogRecord *d = FindDialog(dialog);
    if (d == nullptr)
        return false;
    d->x = static_cast<uint16_t>(x);
    d->y = static_cast<uint16_t>(y);
    return GUI_SetGuiSurfacePosition(GuiHandle(), d->id, x, y);
}

/* 0x18802FD0 (ret 0xC): UnlockOwnerImage(dialog, ctrl): the control must be of kind 9 and an owner image must be locked
 * (LockedKey >= 0). Ends the gfx write of the dialog surface and returns its result. */
bool CC_STDCALL RebuiltGuiEngine::UnlockOwnerImage(void *, int32_t dialog, int32_t ctrl)
{
    GuiDialogRecord *d = FindDialog(dialog);
    if (d == nullptr)
        return false;
    GuiControl *c = FindControl(dialog, ctrl);
    if (c == nullptr || c->type != 9)
        return false;
    if (LockedKey() < 0)
        return false;
    LockedKey() = -1;
    return GUI_EndWriteToSurface(GuiHandle(), d->id);
}

/* 0x188039F0 (ret 0xC): OpenDialog(dialog, proc). Fails when the dialog is missing, already open or proc is null. Loop A clears
 * flag 1 of the controls, fills the text of edit controls without a text slot (through SetText, by name) and reports each control
 * to the callback (phase 3). Then the gfx surface is created and shown, the dialog is marked open, proc(0, 0, 0) is sent, loop B
 * reports each control again (phase 1), the unported renderer 0x18803C70 runs for the id, and the event proc gets {5, 0, packed
 * pointer word, 0}. */
bool CC_STDCALL RebuiltGuiEngine::OpenDialog(void *self, int32_t dialog, GuiDialogCallback proc)
{
    GuiDialogRecord *d = FindDialog(dialog);
    if (d == nullptr || proc == nullptr)
        return false;
    int32_t id = d->id;
    if (OpenedDialog(id) != 0)
        return false;

    GuiSurfaceDescription desc = {};
    desc.left = d->x;
    desc.top = d->y;
    desc.right = static_cast<int32_t>(d->w) + d->x;
    desc.bottom = static_cast<int32_t>(d->h) + d->y;
    desc.flag10 = 1;

    for (uint16_t i = 0; i < d->controlCount; ++i) {
        GuiControl *c = d->Controls() + i;
        if (c->flags & 1)
            c->flags = static_cast<uint8_t>(c->flags & 0xFE);
        if ((c->type == 5 || c->type == 0x14) && c->textSlot < 0) {
            if (!RebuiltGuiEngine::SetText(self, dialog, c->id, OpenDialogBuffer())) {
                GUI_BBSupportTracePrintF(0, "GUI ENGINE: Cannot open dialog. Not enough string cache!");
                return false;
            }
            TextPool()[static_cast<int32_t>(c->textSlot) * 300] = 0;
        }
        NotifyCtrlStatus(dialog, c, 3);
    }

    GUI_CreateGuiSurface(GuiHandle(), id, &desc);
    GUI_SetVisibilityOfGuiSurface(GuiHandle(), id, true);
    OpenedDialog(id) = dialog + 1;
    DialogProcTable()[id] = proc;
    proc(0, 0, 0);

    for (uint16_t i = 0; i < d->controlCount; ++i)
        NotifyCtrlStatus(dialog, d->Controls() + i, 1);

    OriginalRenderDialogs()(id);

    struct {
        int32_t type;
        int32_t ctrl;
        uint32_t packed;
        int32_t extra;
    } event = {5, 0, (EventDataHigh() << 16) + EventDataLow(), 0};
    OriginalEventProc()(&event);
    return true;
}

/* 0x18807860 (ret 8): CloseDialog(dialog): the dialog must be open (OpenedDialog[id] == dialog + 1). Hides its gfx surface, clears
 * the text slots of its controls and forgets their text slot, forgets cached controls of the dialog, destroys the ext tooltip
 * surface when it belongs to the same id, and clears the open and procedure tables. */
bool CC_STDCALL RebuiltGuiEngine::CloseDialog(void *, int32_t dialog)
{
    uint8_t *set = GuiSetBase();
    if (set == nullptr || GuiHandle() == nullptr || GuiOwner() == nullptr)
        return false;
    int32_t count = *reinterpret_cast<int32_t *>(set + 4);
    if (dialog >= count || dialog < 0)
        return false;

    bool open = false;
    for (uint32_t i = 0; i < 14; ++i) {
        if (OpenedDialog(i) == dialog + 1) {
            open = true;
            break;
        }
    }
    if (!open)
        return false;

    GuiDialogRecord *d = FindDialog(dialog);
    if (d == nullptr)
        return false;
    int32_t id = d->id;
    GUI_SetVisibilityOfGuiSurface(GuiHandle(), id, false);

    for (uint16_t i = 0; i < d->controlCount; ++i) {
        GuiControl *c = d->Controls() + i;
        if (c->textSlot >= 0) {
            TextPool()[static_cast<int32_t>(c->textSlot) * 300] = 0;
            TextSlotUsed()[c->textSlot] = 0;
        }
        c->textSlot = -1;
    }

    ForgetCachedControl(2, set, static_cast<uint16_t>(id));
    ForgetCachedControl(3, set, static_cast<uint16_t>(id));
    ForgetCachedControl(0, set, static_cast<uint16_t>(id));
    ForgetCachedControl(1, set, static_cast<uint16_t>(id));

    TooltipWidget &ext = ExtTooltip();
    if (ext.hasSurface != 0 && ext.dialogId == id)
        ext.ReleaseSurface();

    OpenedDialog(static_cast<uint32_t>(id)) = 0;
    DialogProcTable()[id] = nullptr;
    return true;
}

/* 0x18807850 (ret 4): RenderGui(): runs the unported renderer 0x18803C70 for all dialogs (-1), always true */
bool CC_STDCALL RebuiltGuiEngine::RenderGui(void *)
{
    OriginalRenderDialogs()(-1);
    return true;
}

/* 0x18807460 (ret 8): SetCtrlStatusCallback(callback): stores the callback */
void CC_STDCALL RebuiltGuiEngine::SetCtrlStatusCallback(void *, GuiStatusCallback callback)
{
    StatusCallback() = callback;
}

} /* namespace engine::guiengine */
