/* RecreateGfxManager.cpp - RecreateGfxManager (0x4055A0), see MainWindowFunctions.hpp. */
#include <stdlib.h>
#include "mainwindow/MainWindowFunctions.hpp"

#include "msvc6.h"
#include "mainwindow/MainWindowGlobals.hpp"
#include "startup/StartupGfxManagerObject.hpp"
#include "startup/StartupGfxOptions.hpp"

namespace editor::mainwindow {

namespace {

constexpr uintptr_t kGetGfxModeSlot = 0x4450FC;              /* IGfxEngine::GetGfxMode, stdcall, this */
constexpr uintptr_t kSetReloadCallbackSlot = 0x445100;       /* IGfxEngine::SetReloadCallback, stdcall, this, callback */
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
    startup::S4R_GfxManager_Destruct(manager);
    free(manager);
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
        void *block = malloc(kGfxManagerBytes);
        if (block != nullptr) {
            const int32_t gfxMode = reinterpret_cast<GetGfxModeFunction>(OriginalGlobal<uintptr_t>(kGetGfxModeSlot))(GfxEngineObject());
            const int32_t withFlag = gfxMode == kGfxModeWithFlag ? 1 : 0;
            created = reinterpret_cast<editor::GfxManager *>(startup::S4R_GfxManager_Construct(block, withFlag, 1));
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
            GfxEngineObject(), reinterpret_cast<ReloadCallback>(startup::S4R_ApplyStartupGfxOptions));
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
