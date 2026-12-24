/* GuiEngineLookup.hpp - the dialog and control lookups shared by the exports (the same loop in each listing). */
#ifndef S4R_GUI_GUIENGINELOOKUP_HPP
#define S4R_GUI_GUIENGINELOOKUP_HPP

#include <stdint.h>
#include "engine/guiengine/GuiControl.hpp"
#include "engine/guiengine/GuiDialogRecord.hpp"
#include "engine/guiengine/GuiEngineGlobals.hpp"

namespace engine::guiengine {

/* The dialog at index `dialog`, or null when the set, its handle or its owner is missing or the index is out of range. */
inline GuiDialogRecord *FindDialog(int32_t dialog)
{
    uint8_t *set = GuiSetBase();
    if (set == nullptr || GuiHandle() == nullptr || GuiOwner() == nullptr)
        return nullptr;
    int32_t count = *reinterpret_cast<int32_t *>(set + 4);
    if (dialog >= count || dialog < 0)
        return nullptr;
    int32_t offset = *reinterpret_cast<int32_t *>(set + 0x10 + dialog * 4);
    return reinterpret_cast<GuiDialogRecord *>(set + offset);
}

/* The control with id `ctrl` in dialog `dialog`, or null. The id is compared as 32 bits against the 16-bit field. */
inline GuiControl *FindControl(int32_t dialog, int32_t ctrl)
{
    GuiDialogRecord *d = FindDialog(dialog);
    if (d == nullptr)
        return nullptr;
    GuiControl *c = d->Controls();
    for (uint16_t i = 0; i < d->controlCount; ++i, ++c) {
        if (static_cast<uint32_t>(ctrl) == c->id)
            return c;
    }
    return nullptr;
}

/* The dialog record of a control's own dialog (its dialogIndex). */
inline GuiDialogRecord *OwnerDialogOf(const GuiControl *c)
{
    uint8_t *set = GuiSetBase();
    int32_t offset = *reinterpret_cast<int32_t *>(set + 0x10 + c->dialogIndex * 4);
    return reinterpret_cast<GuiDialogRecord *>(set + offset);
}

} /* namespace engine::guiengine */

#endif
