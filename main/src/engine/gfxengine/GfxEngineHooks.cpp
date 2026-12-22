/*
 * GfxEngineHooks.cpp - installs the rebuilt functions of GfxEngine.dll at their original entry points.
 *
 * Each hook writes "E9 rel32" (a jmp to the rebuilt function) over the first 5 bytes of the original. The installer
 * first checks the image base (0x18C00000: the rebuild uses absolute addresses) and the 5 expected bytes of every
 * entry, and writes nothing if one of them differs. S4REBUILD_SKIP=<tag>,<tag> leaves hooks out by tag (the same
 * switch as for the game's hooks), so a rebuilt function can be compared with the original.
 */
#include <string.h>
#include "s4.h"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxDevice_InitHardware.hpp"
#include "engine/gfxengine/RebuiltGfxEngine.hpp"
#include "engine/gfxengine/landscape/Draw.hpp"
#include "engine/gfxengine/landscape/Grid.hpp"
#include "engine/gfxengine/landscape/VertexBuffer.hpp"
#include "engine/gfxengine/landscape/VertexTemplates.hpp"
#include "engine/gfxengine/camera/CameraDraw.hpp"
#include "engine/gfxengine/delta/DeltaBody.hpp"

namespace engine::gfxengine {

namespace {

/* trampolines with the calling convention of the original entry (the rebuilt bodies are plain C++ functions) */
bool CC_STDCALL HookInitEngine(IGfxEngine *self, SGfxRenderConfiguration cfg, bool mmx, int *swError, int *hwError,
                               int *hwInfo)
{
    return RebuiltGfxEngine::From(self)->InitEngine(cfg, mmx, *swError, *hwError, *hwInfo);
}

/* the constructor runs in place: the game allocated the 0x28 bytes (placement new) */
IGfxEngine *CC_THISCALL HookIGfxEngineCtor(IGfxEngine *self)
{
    new (self) RebuiltGfxEngine();
    return self;
}

bool CC_THISCALL HookIsSoftwareRenderingAvailable(IGfxEngine *self)
{
    return RebuiltGfxEngine::From(self)->IsSoftwareRenderingAvailable();
}

bool CC_CDECL HookInitRenderObject(IGfxEngine *self)
{
    return RebuiltGfxEngine::From(self)->InitRenderObject();
}

uint32_t CC_THISCALL HookCreateSoftware(GfxDevice *self, bool fullscreen, void *hwnd)
{
    return self->CreateSoftware(fullscreen, hwnd);
}

bool CC_THISCALL HookInitCommon(GfxDevice *self)
{
    return self->InitCommon();
}

/* IGfxEngine accessors: stdcall (this first), as their exports */
bool CC_STDCALL HookIsGuiMode(IGfxEngine *self) { return RebuiltGfxEngine::From(self)->IsGuiMode(); }
int CC_STDCALL HookGetGfxMode(IGfxEngine *self) { return RebuiltGfxEngine::From(self)->GetGfxMode(); }

/* 0x18C25610: the landscape delta draw, cdecl, two stack arguments (delta/) */
bool CC_CDECL HookDeltaDraw(uint32_t arg1, uint32_t arg2) { return delta::DeltaBody::Draw(arg1, arg2); }
/* 0x18C230F0: the landscape draw, cdecl, two stack arguments (landscape/Draw.cpp) */
bool CC_CDECL HookLandscapeDraw(uint32_t arg1, uint32_t arg2) { return landscape::Draw::Run(arg1, arg2); }
int CC_STDCALL HookGetOutputWidth(IGfxEngine *self) { return RebuiltGfxEngine::From(self)->GetOutputWidth(); }
int CC_STDCALL HookGetOutputHeight(IGfxEngine *self) { return RebuiltGfxEngine::From(self)->GetOutputHeight(); }
bool CC_STDCALL HookIsGfxEngineRebuilded(IGfxEngine *self) { return RebuiltGfxEngine::From(self)->IsGfxEngineRebuilded(); }
int CC_STDCALL HookGetCursorShape(IGfxEngine *self) { return RebuiltGfxEngine::From(self)->GetCursorShape(); }
void CC_STDCALL HookEnableIconLayer(IGfxEngine *self, bool on) { RebuiltGfxEngine::From(self)->EnableIconLayer(on); }
void CC_STDCALL HookSetIconCallbacks(IGfxEngine *self, GfxIconSelectProc select, GfxIconGetProc get)
{
    RebuiltGfxEngine::From(self)->SetIconCallbacks(select, get);
}
void CC_STDCALL HookSetReloadCallback(IGfxEngine *self, GfxReloadProc proc)
{
    RebuiltGfxEngine::From(self)->SetReloadCallback(proc);
}
void CC_STDCALL HookSetOwnerIDCallback(IGfxEngine *self, GfxOwnerIdProc proc)
{
    RebuiltGfxEngine::From(self)->SetOwnerIDCallback(proc);
}
void CC_STDCALL HookSetMiniMapColorCallback(IGfxEngine *self, GfxMiniMapColorProc proc)
{
    RebuiltGfxEngine::From(self)->SetMiniMapColorCallback(proc);
}
void CC_STDCALL HookSetWidthOfLeftGuiBorder(IGfxEngine *self, uint32_t width)
{
    RebuiltGfxEngine::From(self)->SetWidthOfLeftGuiBorder(width);
}
void CC_STDCALL HookSetTickCounterAddress(IGfxEngine *self, void *address)
{
    RebuiltGfxEngine::From(self)->SetTickCounterAddress(address);
}
void CC_STDCALL HookForceMiniMapRefresh(IGfxEngine *self)
{
    RebuiltGfxEngine::From(self)->ForceMiniMapRefresh();
}
void CC_STDCALL HookSetIndexWave1(IGfxEngine *self, uint32_t index, uint8_t value)
{
    RebuiltGfxEngine::From(self)->SetIndexWave1(index, value);
}
void CC_STDCALL HookSetIndexBorderstone(IGfxEngine *self, uint32_t index, uint8_t value)
{
    RebuiltGfxEngine::From(self)->SetIndexBorderstone(index, value);
}
void CC_STDCALL HookSetFoggingUpdateMode(IGfxEngine *self, uint32_t mode)
{
    RebuiltGfxEngine::From(self)->SetFoggingUpdateMode(mode);
}
void CC_STDCALL HookSetFoggingFadingStep(IGfxEngine *self, int32_t step)
{
    RebuiltGfxEngine::From(self)->SetFoggingFadingStep(step);
}
int32_t CC_STDCALL HookGetRenderHeight(IGfxEngine *self, int32_t value)
{
    return RebuiltGfxEngine::From(self)->GetRenderHeight(value);
}
void CC_STDCALL HookSetCursorShape(IGfxEngine *self, bool show, int shape)
{
    RebuiltGfxEngine::From(self)->SetCursorShape(show, shape);
}
void CC_STDCALL HookFixCursor(IGfxEngine *self, bool fix, bool hide)
{
    RebuiltGfxEngine::From(self)->FixCursor(fix, hide);
}
bool CC_STDCALL HookShowFrame(IGfxEngine *self)
{
    return RebuiltGfxEngine::From(self)->ShowFrame();
}
/* 0x18C2E89A: cdecl, four stack arguments (the thunk keeps the binary's convention) */
void CC_CDECL HookLandscapeGridSet(uint32_t mode, int32_t columnsPlusOne, int32_t rowsPlusOne, uint32_t flags)
{
    landscape::Grid::Set(mode, columnsPlusOne, rowsPlusOne, flags);
}
/* 0x18C2C240: the camera window draw, cdecl, two stack arguments (camera/CameraDraw.cpp) */
bool CC_CDECL HookCameraDraw(uint32_t arg1, uint32_t arg2) { return camera::CameraDraw::Run(arg1, arg2); }
/* 0x18C27780: thiscall with an unused this and one unused stack argument (ret 4) */
void CC_STDCALL HookVertexTemplates(uint32_t arg) { landscape::VertexTemplates::Build(arg); }
/* 0x18C27890: no stack arguments (this is unused) */
void CC_CDECL HookResetTextureSlot() { landscape::VertexTemplates::ResetTextureSlot(); }
/* 0x18C2BA60: thiscall on the device object, whose first dword is the vertex buffer (ret 4) */
bool CC_THISCALL HookVertexBuffer(uint32_t *bufferSlot, int32_t count)
{
    return landscape::VertexBuffer::Allocate(bufferSlot, count);
}
/* 0x18C0DEA0: the hardware init, thiscall on the device object */
bool CC_THISCALL HookInitHardware(GfxDevice *self) { return InitHardware(self); }
bool CC_STDCALL HookIsCursorVisible(IGfxEngine *self) { return RebuiltGfxEngine::From(self)->IsCursorVisible(); }
bool CC_STDCALL HookIsCursorFixed(IGfxEngine *self) { return RebuiltGfxEngine::From(self)->IsCursorFixed(); }
bool CC_STDCALL HookIsHardwareEngine(IGfxEngine *self) { return RebuiltGfxEngine::From(self)->IsHardwareEngine(); }
bool CC_STDCALL HookIsHardwareRenderingPossible(IGfxEngine *self)
{
    return RebuiltGfxEngine::From(self)->IsHardwareRenderingPossible();
}
bool CC_STDCALL HookIsSoftwareRenderingPossible(IGfxEngine *self)
{
    return RebuiltGfxEngine::From(self)->IsSoftwareRenderingPossible();
}

struct GfxHook {
    uintptr_t addr;         /* original entry (GfxEngine.dll, image base 0x18C00000) */
    uint8_t expect[5];      /* the first 5 bytes of the original, checked before anything is written */
    void *replacement;      /* the rebuilt function */
    const char *tag;        /* the S4REBUILD_SKIP name */
};

const GfxHook kGfxHooks[] = {
    {0x18C04F80, {0x56, 0x8B, 0xF1, 0x83, 0xC8}, (void *)HookIGfxEngineCtor, "EngineCtor"},
    {0x18C05220, {0x8A, 0x44, 0x24, 0x30, 0x53}, (void *)HookInitEngine, "InitEngine"},
    {0x18C078B0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)HookIsSoftwareRenderingAvailable, "SoftwareProbe"},
    {0x18C01950, {0xA1, 0x58, 0x09, 0xC4, 0x18}, (void *)HookCreateSoftware, "CreateSoftware"},
    {0x18C0F5F0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)HookInitRenderObject, "InitRenderObject"},
    {0x18C0C5C0, {0x83, 0xEC, 0x10, 0x53, 0x55}, (void *)HookInitCommon, "InitCommon"},
    {0x18C05DF0, {0xA0, 0xCA, 0x8F, 0xC3, 0x18}, (void *)HookIsGuiMode, "IsGuiMode"},
    {0x18C05E00, {0xA1, 0x24, 0x90, 0xC3, 0x18}, (void *)HookGetGfxMode, "GetGfxMode"},
    {0x18C05E10, {0xA1, 0xD8, 0x8F, 0xC3, 0x18}, (void *)HookGetOutputWidth, "GetOutputWidth"},
    {0x18C05E20, {0xA1, 0xDC, 0x8F, 0xC3, 0x18}, (void *)HookGetOutputHeight, "GetOutputHeight"},
    {0x18C06B30, {0x8B, 0x0D, 0xF4, 0x64, 0xC6}, (void *)HookIsGfxEngineRebuilded, "IsGfxEngineRebuilded"},
    {0x18C230F0, {0x81, 0xEC, 0xF0, 0x00, 0x00}, (void *)HookLandscapeDraw, "LandscapeDraw"},
    {0x18C0FA30, {0xA1, 0xAC, 0x8F, 0xC3, 0x18}, (void *)HookGetCursorShape, "GetCursorShape"},
    {0x18C06D20, {0x8A, 0x44, 0x24, 0x08, 0xA2}, (void *)HookEnableIconLayer, "EnableIconLayer"},
    {0x18C0FA50, {0xA0, 0xA8, 0x8F, 0xC3, 0x18}, (void *)HookIsCursorVisible, "IsCursorVisible"},
    {0x18C0FB40, {0xA0, 0xB0, 0x65, 0xC6, 0x18}, (void *)HookIsCursorFixed, "IsCursorFixed"},
    {0x18C05CA0, {0x8B, 0x44, 0x24, 0x04, 0x8A}, (void *)HookIsHardwareEngine, "IsHardwareEngine"},
    {0x18C02010, {0x8B, 0x44, 0x24, 0x04, 0x8A}, (void *)HookIsHardwareRenderingPossible, "IsHardwareRenderingPossible"},
    {0x18C02020, {0x8B, 0x44, 0x24, 0x04, 0x8A}, (void *)HookIsSoftwareRenderingPossible, "IsSoftwareRenderingPossible"},
    {0x18C06D00, {0x8B, 0x44, 0x24, 0x08, 0x8B}, (void *)HookSetIconCallbacks, "SetIconCallbacks"},
    {0x18C06E10, {0x8B, 0x44, 0x24, 0x08, 0xA3}, (void *)HookSetReloadCallback, "SetReloadCallback"},
    {0x18C06E20, {0x8B, 0x44, 0x24, 0x08, 0xA3}, (void *)HookSetOwnerIDCallback, "SetOwnerIDCallback"},
    {0x18C06B50, {0x8B, 0x44, 0x24, 0x08, 0xA3}, (void *)HookSetMiniMapColorCallback, "SetMiniMapColorCallback"},
    {0x18C06DB0, {0x8B, 0x44, 0x24, 0x08, 0xA3}, (void *)HookSetWidthOfLeftGuiBorder, "SetWidthOfLeftGuiBorder"},
    {0x18C06E30, {0x8B, 0x44, 0x24, 0x08, 0xA3}, (void *)HookSetTickCounterAddress, "SetTickCounterAddress"},
    {0x18C06C00, {0xC6, 0x05, 0x78, 0x90, 0xC3}, (void *)HookForceMiniMapRefresh, "ForceMiniMapRefresh"},
    {0x18C06E40, {0x8A, 0x44, 0x24, 0x0C, 0x8B}, (void *)HookSetIndexWave1, "SetIndexWave1"},
    {0x18C07080, {0x8A, 0x44, 0x24, 0x0C, 0x8B}, (void *)HookSetIndexBorderstone, "SetIndexBorderstone"},
    {0x18C07CA0, {0x8B, 0x44, 0x24, 0x08, 0xC7}, (void *)HookSetFoggingUpdateMode, "SetFoggingUpdateMode"},
    {0x18C07C40, {0x8B, 0x4C, 0x24, 0x08, 0xA1}, (void *)HookSetFoggingFadingStep, "SetFoggingFadingStep"},
    {0x18C07E90, {0x83, 0xEC, 0x08, 0xDB, 0x44}, (void *)HookGetRenderHeight, "GetRenderHeight"},
    {0x18C0F9A0, {0x56, 0x8B, 0x74, 0x24, 0x10}, (void *)HookSetCursorShape, "SetCursorShape"},
    {0x18C0FA60, {0xA1, 0xF4, 0x64, 0xC6, 0x18}, (void *)HookFixCursor, "FixCursor"},
    {0x18C0F850, {0xA1, 0xD4, 0x8F, 0xC3, 0x18}, (void *)HookShowFrame, "ShowFrame"},
    {0x18C2E89A, {0x60, 0x8B, 0x44, 0x24, 0x24}, (void *)HookLandscapeGridSet, "LandscapeGridSet"},
    {0x18C2C240, {0x81, 0xEC, 0xF0, 0x00, 0x00}, (void *)HookCameraDraw, "CameraDraw"},
    {0x18C27780, {0x83, 0xEC, 0x78, 0xA0, 0xCC}, (void *)HookVertexTemplates, "VertexTemplates"},
    {0x18C27890, {0xA1, 0x04, 0x08, 0xCA, 0x18}, (void *)HookResetTextureSlot, "ResetTextureSlot"},
    {0x18C2BA60, {0x53, 0x56, 0x8B, 0xF1, 0x33}, (void *)HookVertexBuffer, "VertexBuffer"},
    {0x18C0DEA0, {0x64, 0xA1, 0x00, 0x00, 0x00}, (void *)HookInitHardware, "HardwareInit"},
    {0x18C25610, {0xA1, 0x80, 0x90, 0xC3, 0x18}, (void *)HookDeltaDraw, "DeltaDraw"},
    /* IsResolutionPossible (0x18C0FC90) is rebuilt in RebuiltGfxEngine but NOT hooked: with its hook the game crashed in
     * DDRAW.dll right after "gfx engine created" (access violation at 0xA). Add its entry back once that is fixed. */
};

const unsigned kHookCount = sizeof kGfxHooks / sizeof kGfxHooks[0];

bool Skipped(const char *tag, const char *skip)
{
    return skip[0] != 0 && strstr(skip, tag) != NULL;
}

} /* namespace */

/* installs the hooks once, into the GfxEngine.dll mapped at base. Returns true if all the non-skipped hooks are in. */
bool S4R_GfxInstallHooks(unsigned char *base)
{
    static bool tried = false;
    static bool ok = false;
    if (tried)
        return ok;
    tried = true;

    if ((uintptr_t)base != kImageBase) {
        S4R_Log("GfxEngine hooks: not installed, GfxEngine.dll is at %p (the rebuild needs 0x18C00000)", base);
        return false;
    }

    /* a list longer than the buffer comes back empty from GetEnvironmentVariableA, so the buffer is generous */
    char skip[2048] = {};
    GetEnvironmentVariableA("S4REBUILD_SKIP", skip, sizeof skip);

    /* check first: nothing is written unless every entry is as expected */
    for (unsigned i = 0; i < kHookCount; i++) {
        const GfxHook &h = kGfxHooks[i];
        if (Skipped(h.tag, skip))
            continue;
        if (memcmp(base + (h.addr - kImageBase), h.expect, 5) != 0) {
            S4R_Log("GfxEngine hooks: %s at 0x%08X does not have the expected bytes; no hook installed", h.tag,
                    (unsigned)h.addr);
            return false;
        }
    }

    unsigned installed = 0, left = 0;
    for (unsigned i = 0; i < kHookCount; i++) {
        const GfxHook &h = kGfxHooks[i];
        if (Skipped(h.tag, skip)) {
            left++;
            continue;
        }
        unsigned char *at = base + (h.addr - kImageBase);
        DWORD old = 0;
        if (!VirtualProtect(at, 5, PAGE_EXECUTE_READWRITE, &old)) {
            S4R_Log("GfxEngine hooks: VirtualProtect failed at 0x%08X; hooks stop here", (unsigned)h.addr);
            return false;
        }
        int32_t rel = (int32_t)((uintptr_t)h.replacement - (uintptr_t)(at + 5));
        at[0] = 0xE9;
        memcpy(at + 1, &rel, 4);
        VirtualProtect(at, 5, old, &old);
        FlushInstructionCache(GetCurrentProcess(), at, 5);
        installed++;
    }

    ok = true;
    S4R_Log("GfxEngine hooks: %u of %u installed%s", installed, kHookCount,
            left ? " (some left out by S4REBUILD_SKIP)" : "");
    return true;
}
} /* namespace engine::gfxengine */
