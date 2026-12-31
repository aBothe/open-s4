/* EditingClosestMapPoint.cpp - 0x428BF0 (cdecl, four stack arguments, ret). */
#include "editing/EditingClosestMapPoint.hpp"

#include "Original.hpp"

namespace editor {
namespace editing {

namespace {

constexpr uintptr_t kEngineAddress = 0x46CE60;
constexpr uintptr_t kGetClosestMapPointSlot = 0x4450A0;

/* IGfxEngine::GetClosestMapPoint (GfxEngine.dll, stdcall, the engine object as the first argument) */
using GetClosestMapPointFunction = int32_t(CC_STDCALL *)(void *engine, int32_t x, int32_t y, int32_t *outputX,
                                                         int32_t *outputY);

} // namespace

int32_t CC_CDECL S4R_ClosestGfxMapPoint(int32_t x, int32_t y, int32_t *outputX, int32_t *outputY) {
    void *engine = OriginalGlobal<void *>(kEngineAddress);
    if (engine == nullptr)
        return 0; /* the original returns the null engine pointer in eax */
    auto getClosestMapPoint = reinterpret_cast<GetClosestMapPointFunction>(OriginalGlobal<uintptr_t>(kGetClosestMapPointSlot));
    int32_t point = getClosestMapPoint(engine, x, y, outputX, outputY);
    if (point == -1) {
        *outputX = -1;
        *outputY = -1;
    }
    return point;
}

} // namespace editing
} // namespace editor
