/* GuiControl.cpp - SetFlag (0x18806380) and SelectRadio (0x18806500) of GuiEngine2, verified against the listing. */
#include "engine/guiengine/GuiControl.hpp"
#include "engine/guiengine/GuiDialogRecord.hpp"
#include "engine/guiengine/GuiEngineGlobals.hpp"
#include "engine/guiengine/GuiEngineLookup.hpp"

namespace engine::guiengine {

namespace {

/* the key the dialog procedures get: flags in the high word, control id in the low word */
int32_t KeyOf(const GuiControl *c, uint8_t flags)
{
    return static_cast<int32_t>((static_cast<uint32_t>(flags) << 16) + c->id);
}

/* DialogProcTable()[dialog->id](cmd, key, 0); the original does not check the entry */
void Notify(const GuiControl *c, int32_t cmd, int32_t key)
{
    GuiDialogCallback proc = DialogProcTable()[OwnerDialogOf(c)->id];
    proc(cmd, key, 0);
}

} /* namespace */

bool GuiControl::SetFlag(uint8_t mask, bool on)
{
    bool wasSet = (flags & mask) != 0;
    if (wasSet == on)
        return false;
    if (mask == 2) {
        /* the kinds 4, 6, 14, 15, 16 (jump table entry 1, verified) and every kind above 0x13 refuse */
        if (type > 0x13 || type == 4 || type == 6 || type == 14 || type == 15 || type == 16)
            return false;
    }
    flags = on ? static_cast<uint8_t>(flags | mask) : static_cast<uint8_t>(flags & ~mask);
    RedrawFlag() = 1;
    dirty = 1;
    if (mask == 0x40) {
        pending22 = 0;
        Notify(this, 1, KeyOf(this, flags));
        return true;
    }
    if (mask == 2) {
        Notify(this, on ? 5 : 6, KeyOf(this, flags));
        return true;
    }
    if (mask == 0x80 || mask == 4)
        return true;
    Notify(this, 1, KeyOf(this, flags));
    return true;
}

bool GuiControl::SelectRadio()
{
    if ((flags & 1) != 0) {
        if (type == 2)
            return false;
        Notify(this, 3, KeyOf(this, static_cast<uint8_t>(flags & 0xFE)));
        return SetFlag(1, false);
    }
    GuiDialogRecord *d = OwnerDialogOf(this);
    GuiControl *c = d->Controls();
    for (uint16_t i = 0; i < d->controlCount; ++i, ++c) {
        if ((c->type == 3 || c->type == 2) && (c->flags & 1) != 0 && c->group == group && c != this)
            c->SetFlag(1, false);
    }
    bool result = SetFlag(1, true);
    Notify(this, 3, KeyOf(this, static_cast<uint8_t>(flags | 1)));
    return result;
}

} /* namespace engine::guiengine */

/* hook thunks: the original entries are __cdecl with the control as the first argument */
bool CC_CDECL GuiControl_SetFlag(engine::guiengine::GuiControl *c, uint8_t mask, uint8_t on)
{
    return c->SetFlag(mask, on != 0);
}

bool CC_CDECL GuiControl_SelectRadio(engine::guiengine::GuiControl *c)
{
    return c->SelectRadio();
}
