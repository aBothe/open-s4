/*
 * RebuiltGfxEngine_Destruct.cpp - 0x18C04FD0 (rebuilt): the IGfxEngine destructor, exported as ??1IGfxEngine@@QAE@XZ.
 * thiscall, ret 0. The engine object has no fields that need work here; only the global DirectDraw object is released.
 */
#include "s4.h"
#include "engine/gfxengine/RebuiltGfxEngine.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxDeviceLifetime.hpp"

namespace engine::gfxengine {

namespace {

typedef uint32_t(CC_STDCALL *DDSetCoopFn)(void *self, void *hwnd, uint32_t flags);
typedef uint32_t(CC_STDCALL *DDReleaseFn)(void *self);

/* COM: the first dword of the object is its vtable */
inline void **ComVTable(void *object)
{
    return *reinterpret_cast<void ***>(object);
}

} /* namespace */

void RebuiltGfxEngine::Destruct()
{
    /* 0x18C0F400: the render device teardown (GfxDeviceLifetime::ReleaseDevice), no arguments */
    GfxDeviceLifetime::ReleaseDevice();

    void *const dd = DirectDrawGlobal();
    if (dd != NULL) {
        /* SetCooperativeLevel(window, DDSCL_NORMAL = 8): the window handle is the global at 0x18C38FD4 */
        ((DDSetCoopFn)ComVTable(dd)[0x50 / 4])(dd, GAME_VAR(void *, 0x18C38FD4), 0x08);
        ((DDReleaseFn)ComVTable(dd)[2])(dd); /* IUnknown::Release */
        DirectDrawGlobal() = NULL;
    }

    /* the trace line 0x18C38738, level 1 (cdecl, the caller cleans; the original's eax here is the trace function's) */
    ((GfxTraceFn)IAT_PTR(0x18C31000))(1u, reinterpret_cast<const char *>(uintptr_t(0x18C38738)));
}

void CC_THISCALL S4R_RebuiltGfxEngine_Destruct(RebuiltGfxEngine *self)
{
    self->Destruct();
}

} // namespace engine::gfxengine
