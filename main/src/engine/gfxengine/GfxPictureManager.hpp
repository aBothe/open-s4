/*
 * GfxPictureManager.hpp - GfxPictureManager: the 0x9A4-byte object of the device's two object texture caches
 * (GfxDevice::pictureManagers). It begins with a GfxCacheManager; the key table of FindKey follows it. GUESS: the name.
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXPICTUREMANAGER_HPP
#define S4R_ENGINE_GFXENGINE_GFXPICTUREMANAGER_HPP

#include <stddef.h>
#include <stdint.h>
#include "engine/gfxengine/GfxCacheManager.hpp"

namespace engine::gfxengine {

struct GfxPictureManager : GfxCacheManager {
    uint32_t pictureKeys[GfxCacheManager::kEntryCount]; /* +0x824 the key of each cached picture */
};

static_assert(offsetof(GfxPictureManager, pictureKeys) == 0x824, "GfxPictureManager::pictureKeys");
static_assert(sizeof(GfxPictureManager) == 0x9A4, "GfxPictureManager size (operator new(0x9A4))");

} // namespace engine::gfxengine

#endif
