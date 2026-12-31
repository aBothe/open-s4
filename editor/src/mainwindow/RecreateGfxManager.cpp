/* RecreateGfxManager.cpp - RecreateGfxManager (0x4055A0), see MainWindowFunctions.hpp. */
#include "mainwindow/MainWindowFunctions.hpp"

#include "msvc6.h"
#include "mainwindow/MainWindowGlobals.hpp"

namespace editor::mainwindow {

namespace {

constexpr uintptr_t kAllocateAddress = 0x444568;             /* cdecl, the byte count; returns 0 when out of memory */
constexpr uintptr_t kFreeAddress = 0x44452E;                 /* cdecl, one pointer: the game's free wrapper */
constexpr uintptr_t kGfxManagerDestructorAddress = 0x401390; /* thiscall, no arguments; ret; resets the vptr and strings */
constexpr uintptr_t kGfxManagerConstructorAddress = 0x401100; /* thiscall, two stack arguments; ret 8; returns this */
constexpr uintptr_t kGetGfxModeSlot = 0x4450FC;              /* IGfxEngine::GetGfxMode, stdcall, this */
constexpr uintptr_t kSetReloadCallbackSlot = 0x445100;       /* IGfxEngine::SetReloadCallback, stdcall, this, callback */
constexpr uintptr_t kReloadCallbackAddress = 0x404F10;       /* the callback given to the engine (stdcall, three arguments) */
constexpr uint32_t kGfxManagerBytes = 0xC10;
constexpr int32_t kGfxModeWithFlag = 2;                      /* GetGfxMode result that sets the constructor's first argument */
constexpr int32_t kMessageTextId = 0x206;
constexpr int32_t kMessageCaptionId = 2;
constexpr UINT kMessageBoxFlags = 0x2010;                    /* MB_ICONERROR | MB_TASKMODAL */

/* the engine's reload callback type (P6GPAXH_N0: void * stdcall (int, bool, bool)) */
using ReloadCallback = void *(CC_STDCALL *)(int32_t, bool, bool);
using GetGfxModeFunction = int32_t(CC_STDCALL *)(void *engine);
using SetReloadCallbackFunction = void(CC_STDCALL *)(void *engine, ReloadCallback callback);

/* the original's 0x401390 then the game's free (0x44452E) on the same object */
void DestroyGfxManager(editor::GfxManager *manager)
{
    Original<void(CC_THISCALL *)(editor::GfxManager *)>(kGfxManagerDestructorAddress)(manager);
    Original<void(CC_CDECL *)(void *)>(kFreeAddress)(manager);
}

} // namespace

/* 0x4055A0 (no arguments; ret; returns al). The original leaves at once when the GfxManager or the engine is missing.
 * Otherwise the try block of the listing (its SEH frame) runs the steps in order; the handler of the listing (0x40568F)
 * is the catch-all below, which reads the global again (the original does the same). The result is 1 on every path
 * except a failed creation (0) and an exception (0). */
bool RecreateGfxManager()
{
    if (GfxManagerInstance() == nullptr || GfxEngineObject() == nullptr)
        return true;
    try {
        if (GfxManagerInstance() != nullptr)
            DestroyGfxManager(GfxManagerInstance());

        editor::GfxManager *created = nullptr;
        void *block = Original<void *(CC_CDECL *)(uint32_t)>(kAllocateAddress)(kGfxManagerBytes);
        if (block != nullptr) {
            const int32_t gfxMode = reinterpret_cast<GetGfxModeFunction>(OriginalGlobal<uintptr_t>(kGetGfxModeSlot))(GfxEngineObject());
            const int32_t withFlag = gfxMode == kGfxModeWithFlag ? 1 : 0;
            created = Original<editor::GfxManager *(CC_THISCALL *)(void *, int32_t, int32_t)>(kGfxManagerConstructorAddress)(block, withFlag, 1);
        }
        GfxManagerInstance() = created;
        if (created == nullptr)
            return false;

        if (!created->Init()) {
            if (GfxManagerInstance() != nullptr)
                DestroyGfxManager(GfxManagerInstance());
            GfxManagerInstance() = nullptr;
        }
        reinterpret_cast<SetReloadCallbackFunction>(OriginalGlobal<uintptr_t>(kSetReloadCallbackSlot))(
            GfxEngineObject(), Original<ReloadCallback>(kReloadCallbackAddress));
        return true;
    } catch (...) {
        if (GfxManagerInstance() != nullptr)
            DestroyGfxManager(GfxManagerInstance());
        GfxManagerInstance() = nullptr;
        LoadTextBuffers(kMessageTextId, kMessageCaptionId, 0);
        MessageBoxA(nullptr, MessageTextBuffer(), MessageCaptionBuffer(), kMessageBoxFlags);
        return false;
    }
}

} // namespace editor::mainwindow
