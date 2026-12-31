/* EditingClosestMapPoint.cpp - 0x428BF0 (cdecl, four stack arguments, ret). */
#include "editing/EditingClosestMapPoint.hpp"

#include "Original.hpp"
#include "imports/GfxEngineImports.hpp"

namespace editor {
namespace editing {

namespace {

constexpr uintptr_t kEngineAddress = 0x46CE60;


} // namespace

int32_t CC_CDECL S4R_ClosestGfxMapPoint(int32_t x, int32_t y, int32_t *outputX, int32_t *outputY) {
    void *engine = OriginalGlobal<void *>(kEngineAddress);
    if (engine == nullptr)
        return 0; /* the original returns the null engine pointer in eax */
    auto getClosestMapPoint = ::editor::imports::gfxengine::GetClosestMapPoint();
    int32_t point = getClosestMapPoint(engine, x, y, outputX, outputY);
    if (point == -1) {
        *outputX = -1;
        *outputY = -1;
    }
    return point;
}

} // namespace editing
} // namespace editor
