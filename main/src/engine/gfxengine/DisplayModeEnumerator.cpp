/* DisplayModeEnumerator.cpp - see DisplayModeEnumerator.hpp */
#include "s4.h"
#include "engine/gfxengine/DisplayModeEnumerator.hpp"
#include "engine/gfxengine/GfxDevice.hpp"

namespace engine::gfxengine {

uint32_t DisplayModeEnumerator::Record(const DisplayModeDesc *mode)
{
    static const uint32_t kSizes[5][2] = {{640, 480}, {800, 600}, {1024, 768}, {1280, 1024}, {1600, 1200}};
    if (mode == NULL)
        return 0;
    if (mode->bitCount != 16)
        return 1;
    for (int i = 0; i < 5; i++) {
        if (mode->width == kSizes[i][0] && mode->height == kSizes[i][1]) {
            GfxDevice::Current()->resolutionPossible[i] = 1;
            break;
        }
    }
    return 1;
}

/* 0x18C100A0 */
uint32_t CC_STDCALL DisplayModeEnumerator::OnRenderTargetMode(const DisplayModeDesc *mode, void *)
{
    return Record(mode);
}

/* 0x18C10180 */
uint32_t CC_STDCALL DisplayModeEnumerator::OnDirectDrawMode(const DisplayModeDesc *mode, void *)
{
    return Record(mode);
}

} // namespace engine::gfxengine
