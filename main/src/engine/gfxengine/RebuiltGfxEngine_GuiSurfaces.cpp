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
 * The 14 surface slots are the device's slot array (GfxDevice::reserved110, the pointers at 0x18C664F4 + 0x110 + 4 * slot).
 * Each slot holds a GfxSurface wrapper, created by NewSurface and filled by the wrapper's Create (vtable slot 0x2C).
 * Globals used here (absolute addresses, see the accessors below):
 *   0x18C40A68 + 20 * slot   the rect of the surface (left, top, right, bottom) and the description's fifth dword
 *   0x18C40D50 + slot        the visible flag (one byte)
 *   0x18C40D60 + 16 * slot   the source rect of the blit (0, 0, width, height)
 * The helper 0x18C08920 (cdecl, the slot) runs after a new surface or a moved one; it is not rebuilt (GuiSurfaceChanged).
 *
 * The trace texts are the original's, and they go to the trace of BB_Support with level 0 (the original pushes 0).
 */
#include "s4.h"
#include "engine/gfxengine/RebuiltGfxEngine.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"

namespace engine::gfxengine {

namespace {

/* the number of GUI surface slots (the original checks the index with 0 <= index < 0xE) */
constexpr int32_t kGuiSurfaceCount = 0xE;

/* one slot of the rect table at 0x18C40A68 (20 bytes). The RECT is filled from the description: the description's
 * +0x00 and +0x04 are the left and the top, its +0x08 and +0x0C are read as right and bottom (the size is right - left and
 * bottom - top). The fifth dword is the description's +0x10 (its flags): create copies it, nothing reads it here. */
struct GuiSurfaceEntry {
    RECT rect;
    uint32_t extra;
};
static_assert(sizeof(GuiSurfaceEntry) == 0x14, "GuiSurfaceEntry is 20 bytes (the table stride)");

/* one slot of the source rect table at 0x18C40D60 (16 bytes): the blit source of the surface */
struct GuiSourceRect {
    int32_t x;
    int32_t y;
    int32_t width;
    int32_t height;
};
static_assert(sizeof(GuiSourceRect) == 0x10, "GuiSourceRect is 16 bytes (the table stride)");

inline GuiSurfaceEntry *GuiEntries() { return reinterpret_cast<GuiSurfaceEntry *>(uintptr_t(0x18C40A68)); }
inline uint8_t *GuiVisibleFlags() { return reinterpret_cast<uint8_t *>(uintptr_t(0x18C40D50)); }
inline GuiSourceRect *GuiSources() { return reinterpret_cast<GuiSourceRect *>(uintptr_t(0x18C40D60)); }

/* the colour class (0x18C39024): 1 or 2, the same global GetGfxMode returns */
inline int32_t GfxModeGlobal() { return GAME_VAR(int32_t, 0x18C39024); }

/* the 14 slots of the device: the pointers at +0x110 (GfxDevice::reserved110, 14 dwords) */
inline GfxSurface **GuiSlots(GfxDevice *device) { return reinterpret_cast<GfxSurface **>(device->reserved110); }

/* BBSupportTracePrintF at level 0 (the original pushes the level 0 before the text) */
inline void TraceLevel0(const char *text)                                              /* IAT 0x18C31000, cdecl */
{ ((GfxTraceFn)IAT_PTR(0x18C31000))(0, text); }

/* ReportError with its third argument: the original pushes the slot's wrapper (deleted just before) and leaves it on the
 * stack, so the call reads three arguments */
inline void ReportErrorOf(uint32_t hr, const char *what, void *wrapper)               /* 0x18C0FC80, cdecl */
{ ((void(CC_CDECL *)(uint32_t, const char *, void *))0x18C0FC80)(hr, what, wrapper); }

/* 0x18C08920 (cdecl, one argument: the slot). Called after a surface is made or moved; not rebuilt. */
inline void GuiSurfaceChanged(int32_t slot)
{ ((void(CC_CDECL *)(int32_t))0x18C08920)(slot); }

/* the slot's wrapper when the slot is valid and filled, otherwise NULL: the checks shared by the exports
 * 0x18C08270, 0x18C08430, 0x18C08470 and 0x18C08500 (device present, 0 <= slot < 14, flag718 clear, slot filled) */
GfxSurface *FilledSlot(GfxDevice *device, int32_t slot)
{
    if (device == NULL || slot < 0 || slot >= kGuiSurfaceCount)
        return NULL;
    if (device->flag718 != 0)
        return NULL;
    return GuiSlots(device)[slot];
}

/* the wrapper's Create (vtable slot 0x2C, thiscall) with the description, as both create exports call it: the target is
 * the IDirectDraw object (+0x04) for NT4 and the render target (+0x34) otherwise; the size is right - left, bottom - top;
 * the arguments after the size are 1, 0, 0, the colour class being 1, 0, 0 and the fullscreen flag. Returns the HRESULT. */
uint32_t CreateWrapper(GfxDevice *device, GfxSurface *wrapper, const GuiSurfaceEntry &desc)
{
    const bool isNT4 = RenderConfig().isNT4;
    void *target = isNT4 ? static_cast<void *>(device->dd) : static_cast<void *>(device->surface34);
    const uint32_t width = uint32_t(desc.rect.right - desc.rect.left);
    const uint32_t height = uint32_t(desc.rect.bottom - desc.rect.top);
    const uint32_t colourClassOne = GfxModeGlobal() == 1 ? 1u : 0u;
    /* the tenth argument is the fullscreen byte; the original loads only its low byte (mov dl,...), the rest of the
     * dword is not known, so it is passed zero-extended */
    const uint32_t fullscreen = RenderConfig().fullscreen ? 1u : 0u;
    return wrapper->vtable->Create(wrapper, target, width, height, 1, 0, 0, colourClassOne, 0, 0, fullscreen);
}

/* the wrapper's Create failed: the wrapper is deleted, the slot cleared and the error reported ("CreateGuiSurface:") */
void DropFailedWrapper(GfxDevice *device, int32_t slot, uint32_t hr)
{
    GfxSurface *wrapper = GuiSlots(device)[slot];
    GfxDelete(wrapper);
    GuiSlots(device)[slot] = NULL;
    ReportErrorOf(hr, "CreateGuiSurface:", wrapper);
}

/* the slot has its wrapper and the description was accepted: the rect, the visible flag (0), the source rect (0, 0,
 * width, height) and the helper 0x18C08920 */
void StoreNewSurface(int32_t slot, const GuiSurfaceEntry &desc)
{
    GuiSurfaceEntry &entry = GuiEntries()[slot];
    entry = desc;
    GuiVisibleFlags()[slot] = 0;
    GuiSourceRect &source = GuiSources()[slot];
    source.x = 0;
    source.y = 0;
    source.width = entry.rect.right - entry.rect.left;
    source.height = entry.rect.bottom - entry.rect.top;
    GuiSurfaceChanged(slot);
}

/* the description read as the entry: the four RECT values and the flags (see GuiSurfaceEntry) */
GuiSurfaceEntry EntryFromDescription(const GfxGuiSurfaceDescription *desc)
{
    GuiSurfaceEntry entry;
    entry.rect.left = desc->unk00;
    entry.rect.top = desc->unk04;
    entry.rect.right = desc->width;
    entry.rect.bottom = desc->height;
    entry.extra = desc->flags;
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
        TraceLevel0("GFX ENGINE: Call to CreateGuiSurface without initializing the engine before!");
        device = GfxDevice::Current();
    }

    if (!RenderConfig().guiMode)
        return -1;

    /* the first free slot */
    GfxSurface **slots = GuiSlots(device);
    int32_t slot = 0;
    while (slot < kGuiSurfaceCount && slots[slot] != NULL)
        ++slot;
    if (slot >= kGuiSurfaceCount)
        return -1;

    slots[slot] = NewSurface(RenderConfig().isNT4);
    device = GfxDevice::Current();
    if (GuiSlots(device)[slot] == NULL) {
        TraceLevel0("GFX ENGINE: Not enough memory to create surface object!");
        return 0; /* bug of the original kept: 0 is also a valid slot */
    }

    const GuiSurfaceEntry entry = EntryFromDescription(desc);
    const uint32_t hr = CreateWrapper(device, GuiSlots(device)[slot], entry);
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
        TraceLevel0("GFX ENGINE: Call to CreateGuiSurface without initializing the engine before!");
        device = GfxDevice::Current();
    }

    if (surface < 0 || surface >= kGuiSurfaceCount)
        return -1;

    if (!RenderConfig().guiMode) {
        SetGuiSurfacePosition(surface, desc->unk00, desc->unk04);
        return surface;
    }

    GfxSurface **slots = GuiSlots(device);
    if (slots[surface] != NULL)
        return -1;

    slots[surface] = NewSurface(RenderConfig().isNT4);
    device = GfxDevice::Current();
    if (GuiSlots(device)[surface] == NULL) {
        TraceLevel0("GFX ENGINE: Not enough memory to create surface object!");
        return -1;
    }

    const GuiSurfaceEntry entry = EntryFromDescription(desc);
    const uint32_t hr = CreateWrapper(device, GuiSlots(device)[surface], entry);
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
    GfxSurface *wrapper = FilledSlot(device, surface);
    if (wrapper == NULL)
        return false;

    if (!RenderConfig().guiMode) {
        GuiVisibleFlags()[surface] = 0;
        return true;
    }

    wrapper->vtable->Destroy(wrapper);
    /* the slot is read again after the call, as the original does */
    GfxDelete(GuiSlots(GfxDevice::Current())[surface]);
    GuiSlots(GfxDevice::Current())[surface] = NULL;
    GuiVisibleFlags()[surface] = 0;
    return true;
}

/* 0x18C08430: SetVisibilityOfGuiSurface(surface, visible), stdcall, ret 0xC. Stores the low byte of the argument. */
bool RebuiltGfxEngine::SetVisibilityOfGuiSurface(int surface, uint8_t visible)
{
    if (FilledSlot(GfxDevice::Current(), surface) == NULL)
        return false;
    GuiVisibleFlags()[surface] = visible;
    return true;
}

/* 0x18C08470: SetGuiSurfacePosition(surface, x, y), stdcall, ret 0x10. Moves the rect to (x, y) and keeps its size. The
 * helper 0x18C08920 runs afterwards. */
bool RebuiltGfxEngine::SetGuiSurfacePosition(int surface, int x, int y)
{
    if (FilledSlot(GfxDevice::Current(), surface) == NULL)
        return false;

    GuiSurfaceEntry &entry = GuiEntries()[surface];
    const int32_t width = entry.rect.right - entry.rect.left;
    const int32_t height = entry.rect.bottom - entry.rect.top;
    entry.rect.left = x;
    entry.rect.right = x + width;
    entry.rect.top = y;
    entry.rect.bottom = y + height;
    GuiSurfaceChanged(surface);
    return true;
}

/* 0x18C08500: GetGuiSurfacePosition(surface, rect), stdcall, ret 0xC. Copies the four values of the rect to the caller;
 * the caller's pointer is not checked (kept from the original). */
bool RebuiltGfxEngine::GetGuiSurfacePosition(int surface, RECT &rect)
{
    if (FilledSlot(GfxDevice::Current(), surface) == NULL)
        return false;
    rect = GuiEntries()[surface].rect;
    return true;
}

} /* namespace engine::gfxengine */
