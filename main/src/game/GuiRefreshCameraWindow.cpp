/* game/GuiRefreshCameraWindow.cpp - 0x55F2E0 (see GuiRefreshCameraWindow.hpp). A free function: the owner is not known. The EnableCameraWindow and
   SetCameraTriangleSize methods of GfxEngine are called through their import slots (IAT 0x5C11B4 and 0x5C11B8), as no wrapper exists. */
#include "game/InGameDialogState.hpp"
#include "game/CameraView.hpp"
#include "s4.h"
#include "game/GuiRefreshCameraWindow.hpp"
#include "game/CCameraFollow.hpp"
#include "engine/IGfxEngine.hpp"
#include "resources/CTextManager.hpp"

namespace {

/* the camera window arguments: enable flag, then four ints (the original pushes 0xBE and 0xAE first, then 0x332, 0x10, 1) */
constexpr bool kCameraEnabled = true;
constexpr int32_t kCameraArg1 = 0x10;
constexpr int32_t kCameraArg2 = 0x332;
constexpr int32_t kCameraArg3 = 0xAE;
constexpr int32_t kCameraArg4 = 0xBE;

/* the camera triangle size: stored in the global 0x66177C and shifted into the high word */
constexpr int32_t kCameraTriangleSize = 0x18;
constexpr int32_t kCameraTriangleShift = 0x10;

/* 0xA18268: the dword the camera procedure keeps for the object it last hovered (see GuiDialogMessageProcs.cpp) */
::game::simulation::ObjectBase *&HoveredCameraItem() { return ::game::InGameDialogState::Instance().hoveredCameraItem; }

/* the followed object (set by the input processor): the id word at 0xA18262, the serial dwords at 0xA18264 and 0xA18268 */
void ClearFollowedObject()
{
    game::CCameraFollow::FollowId() = 0;
    ::game::CCameraFollow::FollowTag() = 0;
    HoveredCameraItem() = nullptr;
}

/* the global of the triangle size (0x66177C) */
int32_t &CameraTriangleSizeGlobal() { return ::game::CameraView::triangleSize; }

} /* namespace */

/* 0x55F2E0 (cdecl, no arguments; ret 0): see GuiRefreshCameraWindow.hpp. The GfxEngine is read once (0xA32A08); the original reads it
   again for the second call and nothing in between changes it. The caller at 0x55F3AF does not read eax. */
void CC_CDECL S4R_SetupCameraWindow(void)
{
    if (resources::CTextManager::Current() == nullptr)
        return;

    ClearFollowedObject();

    /* the original stores the triangle size before it calls EnableCameraWindow (the store sits between the pushes and the call) */
    CameraTriangleSizeGlobal() = kCameraTriangleSize;
    ((bool (CC_STDCALL *)(engine::IGfxEngine *, bool, int32_t, int32_t, int32_t, int32_t))s4r_slot_gfx_EnableCameraWindow)(
        engine::IGfxEngine::Current(), kCameraEnabled, kCameraArg1, kCameraArg2, kCameraArg3, kCameraArg4);

    ((void (CC_STDCALL *)(engine::IGfxEngine *, int32_t))s4r_slot_gfx_SetCameraTriangleSize)(
        engine::IGfxEngine::Current(), CameraTriangleSizeGlobal() << kCameraTriangleShift);
}
