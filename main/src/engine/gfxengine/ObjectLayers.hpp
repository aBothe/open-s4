/*
 * ObjectLayers.hpp - the object layer pointers of GfxEngine.dll at 0x18C39054 (SetObjectLayerAccess); the GUI mode of
 * RebuildRenderEnvironment clears them.
 */
#ifndef S4R_ENGINE_GFXENGINE_OBJECTLAYERS_HPP
#define S4R_ENGINE_GFXENGINE_OBJECTLAYERS_HPP

#include <stddef.h>
#include "msvc6.h"

namespace engine::gfxengine {

struct ObjectLayers {
    uint16_t *objects;   /* 0x18C39054 */
    uint16_t *layer2;    /* 0x18C39058 */
    int32_t unknown3905C; /* 0x18C3905C: cleared with the two arrays; meaning not known */

    static ObjectLayers &Instance() { return GAME_VAR(ObjectLayers, 0x18C39054); }
};

static_assert(offsetof(ObjectLayers, unknown3905C) == 8, "ObjectLayers::unknown3905C");
static_assert(sizeof(ObjectLayers) == 0xC, "ObjectLayers size");

} /* namespace engine::gfxengine */

#endif
