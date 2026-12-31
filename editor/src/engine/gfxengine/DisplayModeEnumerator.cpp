/* DisplayModeEnumerator.cpp - see DisplayModeEnumerator.hpp */
#include "engine/EditorEngineSupport.hpp"
#include "engine/gfxengine/DisplayModeEnumerator.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/ScreenMode.hpp"

namespace engine::gfxengine {

uint32_t DisplayModeEnumerator::Record(const DisplayModeDesc *mode)
{
    if (mode == NULL)
        return 0;
    if (mode->bitCount != 16)
        return 1;
    for (int i = 0; i < engine::ScreenMode::kCount; i++) {
        const ScreenMode screen = ScreenMode::Of(static_cast<ScreenMode::Id>(i));
        if (mode->width == static_cast<uint32_t>(screen.width) && mode->height == static_cast<uint32_t>(screen.height)) {
            GfxDevice::Current()->resolutionPossible[i] = 1; /* no break: the configured size may be another mode's */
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
