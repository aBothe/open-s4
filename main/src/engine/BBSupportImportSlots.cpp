/* BBSupportImportSlots.cpp - BBSupportImportSlots: the import slot 0x18C31000 of GfxEngine.dll, its trace print. */
#include "s4.h"
#include "BBSupportImports.h"
#include "engine/BBSupportImportSlots.hpp"

namespace engine {

namespace {

const uintptr_t kGfxEngineTraceSlotOffset = 0x31000u; /* 0x18C31000 at its image base */

} /* namespace */

void BBSupportImportSlots::Install()
{
    const HMODULE gfxEngine = GetModuleHandleA("GfxEngine.dll");
    if (gfxEngine == nullptr)
        return;
    void **slot = reinterpret_cast<void **>(reinterpret_cast<uintptr_t>(gfxEngine) + kGfxEngineTraceSlotOffset);
    DWORD old = 0;
    if (!VirtualProtect(slot, sizeof *slot, PAGE_READWRITE, &old))
        return;
    *slot = reinterpret_cast<void *>(&BBSupportTracePrintF);
    VirtualProtect(slot, sizeof *slot, old, &old);
    S4R_Log("BBSupport: the import slot of GfxEngine.dll on the rebuilt function");
}

} /* namespace engine */
