/* GfxManager.cpp - the editor's graphics manager: Init (0x4014E0) and EnableGfxFile (0x401660), see GfxManager.hpp.
 * Imports of S4Editor.exe are read from their IAT slots (OriginalGlobal), as the editor build has no import library for
 * BB_Support.dll or GfxEngine.dll. */
#include "gfx/GfxManager.hpp"

#include "Original.hpp"

namespace editor {
namespace {

/* the original steps of EnableGfxFile (each one has an SEH frame; they stay in S4Editor.exe) */
using StepWithMapped = bool (CC_THISCALL *)(GfxManager *self, int file, int mapped, int version);    /* 0x401810, ret 0xC */
using StepWithVersion = bool (CC_THISCALL *)(GfxManager *self, int file, int version);               /* 0x401D60, 0x402060, 0x402350, 0x402640, ret 8 */
using StepWithFlag = bool (CC_THISCALL *)(GfxManager *self, int file, int version, int flag);       /* 0x402900, 0x402D50, ret 0xC */

/* IGfxEngine::Use4444Palettes (GfxEngine.dll, stdcall, the engine object as its only argument); the engine pointer is the
 * global at 0x46CE60 */
using Use4444PalettesFunction = bool (CC_STDCALL *)(void *engine);
/* BBSupportTracePrintF (BB_Support.dll, cdecl, level and format, then the arguments) */
using TracePrintFFunction = void (*)(unsigned level, const char *format, ...);

} // namespace

/* 0x4014E0 (thiscall, no stack arguments; ret; returns al = 1) */
bool GfxManager::Init()
{
    EnableGfxFile(0x14, 0, 1, 0x3A);
    EnableGfxFile(0x16, 0, 1, 0x3A);
    EnableGfxFile(0x15, 0, 1, 0x3A);
    EnableGfxFile(0x17, 0, 1, 0x3A);
    EnableGfxFile(0x18, 0, 1, 0x3A);
    EnableGfxFile(0x0A, 1, 1, 0x3F);
    EnableGfxFile(0x0C, 1, 1, 0x3F);
    EnableGfxFile(0x0B, 1, 1, 0x3F);
    EnableGfxFile(0x0D, 1, 1, 0x3F);
    EnableGfxFile(0x0E, 1, 1, 0x3F);
    EnableGfxFile(0x03, 2, 1, 0x0A);
    EnableGfxFile(0x05, 3, 1, 0x55);
    EnableGfxFile(0x07, 6, 1, 0x1A);
    EnableGfxFile(0x08, 5, 1, 0x0D);

    void *engine = OriginalGlobal<void *>(0x46CE60);
    const bool use4444 = reinterpret_cast<Use4444PalettesFunction>(OriginalGlobal<uintptr_t>(0x4450EC))(engine);
    if (use4444) {
        EnableGfxFile(0x04, 7, 1, 0x21);
        if (flagC0C != 0)
            EnableGfxFile(0x24, 7, 1, 0x0C);
    } else {
        EnableGfxFile(0x06, 7, 1, 0x21);
        if (flagC0C != 0)
            EnableGfxFile(0x25, 7, 1, 0x0C);
    }

    EnableGfxFile(0x1E, 4, 1, 0x09);
    EnableGfxFile(0x20, 4, 1, 0x09);
    EnableGfxFile(0x1F, 4, 1, 0x09);
    EnableGfxFile(0x22, 4, 1, 0x09);

    /* 0x404F10 (stdcall, three arguments; ret 0xC): the caller pushes the flag last, so it is the third argument */
    Original<void (CC_STDCALL *)(int, int, int)>(0x404F10)(1, 1, flagBf4 == 0 ? 1 : 0);
    return true;
}

/* 0x401660 (thiscall, four stack arguments: file, type, mapped, version; ret 0x10; returns al). Trace first, then the switch
 * of the listing: types 0..10; a type above 10 (unsigned) returns false. */
bool GfxManager::EnableGfxFile(int file, int type, int mapped, int version)
{
    const TracePrintFFunction trace = reinterpret_cast<TracePrintFFunction>(OriginalGlobal<uintptr_t>(0x445028));
    trace(2, "GfxManager.cpp: Enabling GfxFile %d", file);

    if (static_cast<unsigned>(type) > 10u)
        return false;

    switch (type) {
    case 9: /* 0x40176A: the last step sets lastEnabledFile when it succeeds */
        if (!Original<StepWithMapped>(0x401810)(this, file, mapped, version))
            return false;
        if (!Original<StepWithVersion>(0x401D60)(this, file, version))
            return false;
        if (!Original<StepWithFlag>(0x402900)(this, file, version, 1))
            return false;
        if (!Original<StepWithFlag>(0x402D50)(this, file, version, 1))
            return false;
        lastEnabledFile = file;
        return true;
    case 10: /* 0x4017B9: one step only */
        return Original<StepWithMapped>(0x401810)(this, file, mapped, version);
    case 8: /* 0x401721 */
        if (!Original<StepWithMapped>(0x401810)(this, file, mapped, version))
            return false;
        if (!Original<StepWithVersion>(0x401D60)(this, file, version))
            return false;
        return FinishGfxFile(file, version);
    case 2: /* 0x4016E6 */
        if (!Original<StepWithMapped>(0x401810)(this, file, mapped, version))
            return false;
        if (!Original<StepWithVersion>(0x401D60)(this, file, version))
            return false;
        if (!Original<StepWithVersion>(0x402060)(this, file, version))
            return false;
        if (!Original<StepWithVersion>(0x402350)(this, file, version))
            return false;
        return FinishGfxFile(file, version);
    default: /* 0x40168E: types 0, 1, 3, 4, 5, 6, 7 */
        if (!Original<StepWithMapped>(0x401810)(this, file, mapped, version))
            return false;
        if (!Original<StepWithVersion>(0x401D60)(this, file, version))
            return false;
        if (!Original<StepWithVersion>(0x402060)(this, file, version))
            return false;
        if (!Original<StepWithVersion>(0x402350)(this, file, version))
            return false;
        if (!Original<StepWithVersion>(0x402640)(this, file, version))
            return false;
        return FinishGfxFile(file, version);
    }
}

/* the end of EnableGfxFile for types 0..8 (listing 0x401740): 0x402900 and 0x402D50 with flag 0 */
bool GfxManager::FinishGfxFile(int file, int version)
{
    if (!Original<StepWithFlag>(0x402900)(this, file, version, 0))
        return false;
    return Original<StepWithFlag>(0x402D50)(this, file, version, 0);
}

/* hook entry points: the original's convention (this in ecx, stack arguments callee-popped) */
bool CC_THISCALL S4R_GfxManager_Init(GfxManager *self)
{
    return self->Init();
}

bool CC_THISCALL S4R_GfxManager_EnableGfxFile(GfxManager *self, int file, int type, int mapped, int version)
{
    return self->EnableGfxFile(file, type, mapped, version);
}

} // namespace editor
