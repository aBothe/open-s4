/*
 * RebuiltGfxEngine_GuiSurfaces.cpp - the GUI surface exports of IGfxEngine (GfxEngine.dll), rebuilt as methods of
 * RebuiltGfxEngine (see RebuiltGfxEngine.hpp):
 *   CreateGuiSurface(desc)           0x18C07EE0  stdcall (this, desc), ret 8: the new slot, -1 on failure, 0 when the
 *                                                wrapper cannot be allocated (kept from the original)
 *   CreateGuiSurface(surface, desc)  0x18C080B0  stdcall (this, surface, desc), ret 0xC: the slot, or -1
 *   DestroyGuiSurface(surface)       0x18C08270  stdcall (this, surface), ret 8, bool
 *   SetVisibilityOfGuiSurface(s, v)  0x18C08430  stdcall (this, surface, visible), ret 0xC, bool (the low byte of v)
 *   SetGuiSurfacePosition(s, x, y)   0x18C08470  stdcall (this, surface, x, y), ret 0x10, bool
 *   GetGuiSurfacePosition(s, rect)   0x18C08500  stdcall (this, surface, RECT &), ret 0xC, bool
 *
 * The 14 surface slots are GuiSurfaceSlots (GfxSurface wrappers, created by NewSurface and filled by the wrapper's
 * Create, vtable slot 0x2C); their rects and visible flags are GfxGuiSurfaceTable.
 *
 * The trace texts are the original's, and they go to the trace of BB_Support with level 0 (the original pushes 0).
 */
#include "s4.h"
#include "engine/gfxengine/RebuiltGfxEngine.hpp"
#include "engine/gfxengine/DeviceQueries.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxGuiSurfaceTable.hpp"
#include "engine/gfxengine/GuiSurfaceClip.hpp"
#include "engine/gfxengine/GuiSurfaceSlots.hpp"

namespace engine::gfxengine {

namespace {

/* ReportError with its third argument: the original pushes the slot's wrapper (deleted just before) and leaves it on the
 * stack, so the call reads three arguments */
inline void ReportErrorOf(uint32_t hr, const char *what, void *wrapper)               /* 0x18C0FC80, cdecl */
{ ((void(CC_CDECL *)(uint32_t, const char *, void *))0x18C0FC80)(hr, what, wrapper); }

/* the wrapper's Create (vtable slot 0x2C, thiscall) with the description, as both create exports call it: the target is
 * the IDirectDraw object (+0x04) for NT4 and the render target (+0x34) otherwise; the size is right - left, bottom - top;
 * the arguments after the size are 1, 0, 0, the colour class being 1, 0, 0 and the fullscreen flag. Returns the HRESULT. */
uint32_t CreateWrapper(GfxDevice *device, GfxSurface *wrapper, const GfxGuiSurfaceEntry &desc)
{
    const bool isNT4 = RenderConfig().isNT4;
    void *target = isNT4 ? static_cast<void *>(device->dd) : static_cast<void *>(device->surface34);
    const uint32_t width = uint32_t(desc.rect.right - desc.rect.left);
    const uint32_t height = uint32_t(desc.rect.bottom - desc.rect.top);
    const uint32_t colourClassOne = DeviceQueries::ColourClass() == 1 ? 1u : 0u;
    /* the tenth argument is the fullscreen byte; the original loads only its low byte (mov dl,...), the rest of the
     * dword is not known, so it is passed zero-extended */
    const uint32_t fullscreen = RenderConfig().fullscreen ? 1u : 0u;
    return wrapper->vtable->Create(wrapper, target, width, height, 1, 0, 0, colourClassOne, 0, 0, fullscreen);
}

/* the wrapper's Create failed: the wrapper is deleted, the slot cleared and the error reported ("CreateGuiSurface:") */
void DropFailedWrapper(GfxDevice *device, int32_t slot, uint32_t hr)
{
    GfxSurface *wrapper = GuiSurfaceSlots::Of(device)[slot];
    GfxDelete(wrapper);
    GuiSurfaceSlots::Of(device)[slot] = NULL;
    ReportErrorOf(hr, "CreateGuiSurface:", wrapper);
}

/* the slot has its wrapper and the description was accepted: the rect, the visible flag (0), the source rect (0, 0,
 * width, height) and GuiSurfaceClip::Clip */
void StoreNewSurface(int32_t slot, const GfxGuiSurfaceEntry &desc)
{
    GfxGuiSurfaceEntry &entry = GfxGuiSurfaceTable::Entry(slot);
    entry = desc;
    GfxGuiSurfaceTable::Visible(slot) = 0;
    RECT &source = GfxGuiSurfaceTable::SurfaceRect(slot);
    source.left = 0;
    source.top = 0;
    source.right = entry.rect.right - entry.rect.left;
    source.bottom = entry.rect.bottom - entry.rect.top;
    GuiSurfaceClip::Clip(slot);
}

/* the description read as the entry: the four RECT values and the flags (see GfxGuiSurfaceEntry) */
GfxGuiSurfaceEntry EntryFromDescription(const GfxGuiSurfaceDescription *desc)
{
    GfxGuiSurfaceEntry entry;
    entry.rect.left = desc->unk00;
    entry.rect.top = desc->unk04;
    entry.rect.right = desc->width;
    entry.rect.bottom = desc->height;
    entry.flags = desc->flags;
    return entry;
}

} /* namespace */

/* 0x18C07EE0: CreateGuiSurface(desc), stdcall, ret 8. Makes a new surface in the first free slot (0..13). Without
 * the device, with flag718 set, without guiMode or without a free slot it returns -1. When the wrapper cannot be allocated
 * it returns 0 (the original's value, kept). A failed Create deletes the wrapper and returns -1. */
int RebuiltGfxEngine::CreateGuiSurface(GfxGuiSurfaceDescription *desc)
{
    GfxDevice *device = GfxDevice::Current();
    if (device == NULL)
        return -1;
    if (device->flag718 != 0)
        return -1;

    /* not initialized: the trace only (the original goes on) */
    if (renderFlag == 0 && device->initFlag6F5 == 0 && device->initFlag6F4 == 0) {
        GuiSurfaceSlots::TraceLevel0("GFX ENGINE: Call to CreateGuiSurface without initializing the engine before!");
        device = GfxDevice::Current();
    }

    if (!RenderConfig().guiMode)
        return -1;

    /* the first free slot */
    GfxSurface **slots = GuiSurfaceSlots::Of(device);
    int32_t slot = 0;
    while (slot < GuiSurfaceSlots::kCount && slots[slot] != NULL)
        ++slot;
    if (slot >= GuiSurfaceSlots::kCount)
        return -1;

    slots[slot] = NewSurface(RenderConfig().isNT4);
    device = GfxDevice::Current();
    if (GuiSurfaceSlots::Of(device)[slot] == NULL) {
        GuiSurfaceSlots::TraceLevel0("GFX ENGINE: Not enough memory to create surface object!");
        return 0; /* bug of the original kept: 0 is also a valid slot */
    }

    const GfxGuiSurfaceEntry entry = EntryFromDescription(desc);
    const uint32_t hr = CreateWrapper(device, GuiSurfaceSlots::Of(device)[slot], entry);
    if (hr != 0) {
        DropFailedWrapper(device, slot, hr);
        return -1;
    }
    StoreNewSurface(slot, entry);
    return slot;
}

/* 0x18C080B0: CreateGuiSurface(surface, desc), stdcall, ret 0xC. Without guiMode it moves the existing surface to the
 * description's left and top (SetGuiSurfacePosition) and returns the index, whatever that call answers. With guiMode it
 * makes the surface in that slot, which must be empty; it returns -1 on failure (not 0 as the other export does). */
int RebuiltGfxEngine::CreateGuiSurface(int surface, GfxGuiSurfaceDescription *desc)
{
    GfxDevice *device = GfxDevice::Current();
    if (device == NULL || device->flag718 != 0)
        return -1;

    /* not initialized: the trace only (the original goes on) */
    if (renderFlag == 0 && device->initFlag6F5 == 0 && device->initFlag6F4 == 0) {
        GuiSurfaceSlots::TraceLevel0("GFX ENGINE: Call to CreateGuiSurface without initializing the engine before!");
        device = GfxDevice::Current();
    }

    if (surface < 0 || surface >= GuiSurfaceSlots::kCount)
        return -1;

    if (!RenderConfig().guiMode) {
        SetGuiSurfacePosition(surface, desc->unk00, desc->unk04);
        return surface;
    }

    GfxSurface **slots = GuiSurfaceSlots::Of(device);
    if (slots[surface] != NULL)
        return -1;

    slots[surface] = NewSurface(RenderConfig().isNT4);
    device = GfxDevice::Current();
    if (GuiSurfaceSlots::Of(device)[surface] == NULL) {
        GuiSurfaceSlots::TraceLevel0("GFX ENGINE: Not enough memory to create surface object!");
        return -1;
    }

    const GfxGuiSurfaceEntry entry = EntryFromDescription(desc);
    const uint32_t hr = CreateWrapper(device, GuiSurfaceSlots::Of(device)[surface], entry);
    if (hr != 0) {
        DropFailedWrapper(device, surface, hr);
        return -1;
    }
    StoreNewSurface(surface, entry);
    return surface;
}

/* 0x18C08270: DestroyGuiSurface(surface), stdcall, ret 8. Without guiMode the surface is only hidden (its slot stays
 * filled, kept from the original). With guiMode its wrapper is destroyed (vtable slot 0), deleted, the slot cleared and the
 * surface hidden. */
bool RebuiltGfxEngine::DestroyGuiSurface(int surface)
{
    GfxDevice *device = GfxDevice::Current();
    GfxSurface *wrapper = GuiSurfaceSlots::Usable(device, surface);
    if (wrapper == NULL)
        return false;

    if (!RenderConfig().guiMode) {
        GfxGuiSurfaceTable::Visible(surface) = 0;
        return true;
    }

    wrapper->vtable->Destroy(wrapper);
    /* the slot is read again after the call, as the original does */
    GfxDelete(GuiSurfaceSlots::Of(GfxDevice::Current())[surface]);
    GuiSurfaceSlots::Of(GfxDevice::Current())[surface] = NULL;
    GfxGuiSurfaceTable::Visible(surface) = 0;
    return true;
}

/* 0x18C08430: SetVisibilityOfGuiSurface(surface, visible), stdcall, ret 0xC. Stores the low byte of the argument. */
bool RebuiltGfxEngine::SetVisibilityOfGuiSurface(int surface, uint8_t visible)
{
    if (GuiSurfaceSlots::Usable(GfxDevice::Current(), surface) == NULL)
        return false;
    GfxGuiSurfaceTable::Visible(surface) = visible;
    return true;
}

/* 0x18C08470: SetGuiSurfacePosition(surface, x, y), stdcall, ret 0x10. Moves the rect to (x, y) and keeps its size. The
 * clipped rects are derived again (GuiSurfaceClip). */
bool RebuiltGfxEngine::SetGuiSurfacePosition(int surface, int x, int y)
{
    if (GuiSurfaceSlots::Usable(GfxDevice::Current(), surface) == NULL)
        return false;

    GfxGuiSurfaceEntry &entry = GfxGuiSurfaceTable::Entry(surface);
    const int32_t width = entry.rect.right - entry.rect.left;
    const int32_t height = entry.rect.bottom - entry.rect.top;
    entry.rect.left = x;
    entry.rect.right = x + width;
    entry.rect.top = y;
    entry.rect.bottom = y + height;
    GuiSurfaceClip::Clip(surface);
    return true;
}

/* 0x18C08500: GetGuiSurfacePosition(surface, rect), stdcall, ret 0xC. Copies the four values of the rect to the caller;
 * the caller's pointer is not checked (kept from the original). */
bool RebuiltGfxEngine::GetGuiSurfacePosition(int surface, RECT &rect)
{
    if (GuiSurfaceSlots::Usable(GfxDevice::Current(), surface) == NULL)
        return false;
    rect = GfxGuiSurfaceTable::Entry(surface).rect;
    return true;
}

} /* namespace engine::gfxengine */
