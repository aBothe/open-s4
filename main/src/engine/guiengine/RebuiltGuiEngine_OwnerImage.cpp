/* RebuiltGuiEngine_OwnerImage.cpp - LockOwnerImage (0x18802E20) and EraseOwnerImage (0x18803070) of GuiEngine2.dll, checked
 * against the listings: frame offsets (the originals read their arguments above the locals), the owner lookup (vtable slot 0,
 * thiscall, two stack arguments: an out block of 0x2D0 bytes and the key), the GfxEngine calls, the blit helper 0x18802150
 * (unported, cdecl, eleven arguments, the caller pops them), ret 0x18 / ret 0xC and the return values.
 *
 * Frame of LockOwnerImage (S = esp after the prologue): out[0] at S+0x10, out[1] at S+0x14. EraseOwnerImage: out[0] at S+0x14,
 * out[1] at S+0x18; its pitch local is at S+0x10. */
#include "engine/guiengine/blit/PaletteBlit.hpp"
#include <stdint.h>
#include "engine/guiengine/RebuiltGuiEngine.hpp"
#include "engine/guiengine/GuiControl.hpp"
#include "engine/guiengine/GuiDialogRecord.hpp"
#include "engine/guiengine/GuiEngineGlobals.hpp"
#include "engine/guiengine/GuiEngineLookup.hpp"
#include "engine/guiengine/GuiImports.hpp"

namespace engine::guiengine {

namespace {

/* the out block of the owner lookup, 0x2D0 bytes: both originals reserve that much for it (sub esp 0x2D0 / 0x2D4 with the
 * pitch) and the lookup fills more than the two dwords they read. image and extra are guesses: an image block pointer and a
 * second pointer-sized value. */
struct OwnerImageRef {
    uint32_t image;
    uint32_t extra;
    uint8_t rest[0x2D0 - 8];
};
static_assert(sizeof(OwnerImageRef) == 0x2D0, "OwnerImageRef");

/* owner lookup, slot 0 of the owner object (the game's CGfxManager, 0x585E30): thiscall, (out, key); the originals push the
 * key first, so out is the first argument. The callee pops both. */
typedef void (CC_THISCALL *OwnerLookupFn)(void *owner, OwnerImageRef *out, uint32_t key);

/* 0x18802150: blit of the owner image rows into the locked surface */
void OwnerImageBlit(void *image, uint32_t recW, uint32_t ctrlX, uint32_t ctrlY, uint32_t ctrlW, uint32_t ctrlH,
                    uint16_t *pixels, uint32_t pitch, uint32_t ctrlX2, uint32_t ctrlY2, uint32_t extra)
{
    blit::PaletteBlit::CopyRows(static_cast<int32_t>(reinterpret_cast<uintptr_t>(image)), static_cast<int32_t>(recW),
                          static_cast<int32_t>(ctrlX), static_cast<int32_t>(ctrlY), static_cast<int32_t>(ctrlW),
                          static_cast<int32_t>(ctrlH), static_cast<int32_t>(reinterpret_cast<uintptr_t>(pixels)),
                          static_cast<int32_t>(pitch), static_cast<int32_t>(ctrlX2), static_cast<int32_t>(ctrlY2),
                          static_cast<int32_t>(extra));
}

/* the owner lookup: the owner's slot 0 with &out and key = the record's ownerKey */
void LookupOwnerImage(uint16_t key, OwnerImageRef *out)
{
    void *owner = GuiOwner();
    void **vtable = *static_cast<void ***>(owner);
    reinterpret_cast<OwnerLookupFn>(vtable[0])(owner, out, key);
}

/* the trace of both functions when the owner returns no image (0x1880B044) */
void TraceOwnerImageNotAccessible()
{
    GUI_BBSupportTracePrintF(0, "GUI ENGINE: Background gfx in owner draw control not accessible!");
}

} /* namespace */

/* 0x18802E20 (stdcall, ret 0x18): LockOwnerImage(dialog, ctrl, rect, pixels, pitch). Zeroes rect, *pixels and *pitch first.
 * Needs the set, handle and owner, an open dialog with the control (kind 9) and no owner image locked (LockedKey < 0).
 * Looks the image up through the owner, gets the surface pointer from BeginWriteToSurface (the record id, *pitch), stores
 * it in *pixels, sets LockedKey to the record id, runs the blit, then moves *pixels by pitch/2 * y and by x (in pixels). */
bool CC_STDCALL RebuiltGuiEngine::LockOwnerImage(void *, int32_t dialog, int32_t ctrl, int32_t *rect, uint16_t **pixels,
                                                 uint32_t *pitch)
{
    *pixels = nullptr;
    *pitch = 0;
    rect[0] = 0;
    rect[1] = 0;
    rect[2] = 0;
    rect[3] = 0;

    GuiDialogRecord *d = FindDialog(dialog);
    if (d == nullptr)
        return false;
    GuiControl *c = FindControl(dialog, ctrl);
    if (c == nullptr || c->type != 9)
        return false;
    if (LockedKey() >= 0)
        return false;

    OwnerImageRef out = {};
    LookupOwnerImage(d->ownerKey, &out);
    if (out.image == 0 || out.extra == 0) {
        TraceOwnerImageNotAccessible();
        return false;
    }

    *pixels = GUI_BeginWriteToSurface(GuiHandle(), d->id, pitch);
    if (*pixels == nullptr)
        return false;
    LockedKey() = d->id;

    OwnerImageBlit(reinterpret_cast<void *>(uintptr_t(out.image) + 0xC), d->w, c->x, c->y, c->w, c->h, *pixels, *pitch,
                     c->x, c->y, out.extra);

    /* *pixels += (pitch / 2) * y * 2 bytes, then += 2 * x bytes */
    uint32_t rowBytes = ((*pitch >> 1) * uint32_t(c->y)) << 1;
    *pixels = reinterpret_cast<uint16_t *>(reinterpret_cast<uint8_t *>(*pixels) + rowBytes + 2u * uint32_t(c->x));
    return true;
}

/* 0x18803070 (stdcall, ret 0xC): EraseOwnerImage(dialog, ctrl). Same checks as LockOwnerImage (LockedKey must be < 0, the
 * control kind 9), but LockedKey is not set. It blits the owner image into the surface and ends the write: the result is the
 * result of EndWriteToSurface. */
bool CC_STDCALL RebuiltGuiEngine::EraseOwnerImage(void *, int32_t dialog, int32_t ctrl)
{
    GuiDialogRecord *d = FindDialog(dialog);
    if (d == nullptr)
        return false;
    GuiControl *c = FindControl(dialog, ctrl);
    if (c == nullptr || c->type != 9)
        return false;
    if (LockedKey() >= 0)
        return false;

    OwnerImageRef out = {};
    LookupOwnerImage(d->ownerKey, &out);
    if (out.image == 0 || out.extra == 0) {
        TraceOwnerImageNotAccessible();
        return false;
    }

    uint32_t pitch = 0;
    uint16_t *pixels = GUI_BeginWriteToSurface(GuiHandle(), d->id, &pitch);
    if (pixels == nullptr)
        return false;

    OwnerImageBlit(reinterpret_cast<void *>(uintptr_t(out.image) + 0xC), d->w, c->x, c->y, c->w, c->h, pixels, pitch, c->x,
                     c->y, out.extra);
    return GUI_EndWriteToSurface(GuiHandle(), d->id);
}

} /* namespace engine::guiengine */
