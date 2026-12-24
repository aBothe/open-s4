/* RebuiltGuiEngine_Layout.cpp - Resize of GuiEngine2.dll (IGuiEngine::Resize, 0x18807450: stdcall, this and four ints, ret 0x14)
 * and its body ResizeSurfaces (0x18807470: cdecl, no arguments, plain ret). Checked against the listing: ret sizes, the order of
 * every push, the flag byte of the description, the status callback arguments and the calls after them.
 * Unported callee: 0x18803C70 (render dialogs: cdecl, one argument), called by address. */
#include <stdint.h>
#include "engine/guiengine/RebuiltGuiEngine.hpp"
#include "engine/guiengine/GuiControl.hpp"
#include "engine/guiengine/GuiDialogRecord.hpp"
#include "engine/guiengine/GuiEngineGlobals.hpp"
#include "engine/guiengine/GuiImports.hpp"
#include "engine/guiengine/GuiSurfaceDescription.hpp"

namespace engine::guiengine {

namespace {

typedef void (CC_CDECL *RenderDialogsFn)(int32_t dialog);

/* 0x18803C70 (cdecl, one argument): the unported renderer, called with the record slot index */
RenderDialogsFn OriginalRenderDialogs() { return reinterpret_cast<RenderDialogsFn>(uintptr_t(0x18803C70)); }

} /* namespace */

/* 0x18807450 (stdcall, this and four ints, ret 0x14): the listing calls the body and does not read the four ints
 * (guess: the new size of the screen). The renderer and the dialog procedure run only for open slots (see the body). */
void CC_STDCALL RebuiltGuiEngine::Resize(void *, int32_t, int32_t, int32_t, int32_t)
{
    ResizeSurfaces();
}

/* 0x18807470 (cdecl, no arguments, plain ret). Returns at once unless the GFX handle, the dialog set and the owner are all set.
 * For each record slot k = 0..13 (OpenedDialog(k)):
 *   1. hides the GUI surface k (SetVisibilityOfGuiSurface(handle, k, false)), open or not;
 *   2. when the slot is open: the record gets a surface {x, y, x + w, y + h} with flag10 = 1, the surface is shown
 *      (SetVisibility with the record id), and when a status callback is set every control is reported with phase 4
 *      (dialog = slot - 1) and flag 4 is set to !result (SetFlag);
 *   3. the renderer 0x18803C70 runs for the slot, then the dialog procedure of the record gets event 0xB (null entries skipped).
 * The listing reads the slot again for each control (the dialog number), as this port does. */
void CC_CDECL RebuiltGuiEngine::ResizeSurfaces(void)
{
    if (GuiHandle() == nullptr || GuiSetBase() == nullptr || GuiOwner() == nullptr)
        return;
    for (int32_t k = 0; k < 14; ++k) {
        GUI_SetVisibilityOfGuiSurface(GuiHandle(), k, false);
        int32_t opened = OpenedDialog(static_cast<uint32_t>(k));
        if (opened == 0)
            continue;
        uint8_t *set = GuiSetBase();
        GuiDialogRecord *record = reinterpret_cast<GuiDialogRecord *>(
            set + *reinterpret_cast<int32_t *>(set + 0x10 + (opened - 1) * 4));

        GuiSurfaceDescription desc;
        desc.left = record->x;
        desc.top = record->y;
        desc.right = record->x + record->w;
        desc.bottom = record->y + record->h;
        desc.flag10 = 1;
        GUI_CreateGuiSurface(GuiHandle(), record->id, &desc);
        GUI_SetVisibilityOfGuiSurface(GuiHandle(), record->id, true);

        if (StatusCallback() != nullptr) {
            for (uint32_t i = 0; i < record->controlCount; ++i) {
                GuiControl *c = &record->Controls()[i];
                bool flag = (c->flags & 4) == 0;
                bool result = StatusCallback()(OpenedDialog(static_cast<uint32_t>(k)) - 1, c->id, c->type, flag ? 1 : 0, 4);
                c->SetFlag(4, !result);
            }
        }

        OriginalRenderDialogs()(k);
        GuiDialogCallback proc = DialogProcTable()[record->id];
        if (proc != nullptr)
            proc(0xB, 0, 0);
    }
}

} /* namespace engine::guiengine */
