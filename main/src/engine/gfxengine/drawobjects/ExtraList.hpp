/*
 * ExtraList.hpp - the object at 0x18C7676C that gives DrawObjects more items to draw per row. GUESS: the names.
 */
#ifndef S4R_ENGINE_GFXENGINE_DRAWOBJECTS_EXTRALIST_HPP
#define S4R_ENGINE_GFXENGINE_DRAWOBJECTS_EXTRALIST_HPP

#include "engine/gfxengine/GfxVariables.hpp"
#include "msvc6.h"
#include "engine/gfxengine/drawobjects/ObjectRecord.hpp"

namespace engine::gfxengine::drawobjects {

class ExtraList {
public:
    static ExtraList *Current() { return GAME_VAR(ExtraList *, (GFX_ADDR(S4R_engineCallbacks) + 0x30)); }
    /* vtable slot 0: announces the area that is drawn (five arguments of Setup) */
    virtual void CC_THISCALL Prepare(int32_t firstX, int32_t firstY, int32_t middle, int32_t lastRow, int32_t lastX) = 0;
    virtual ObjectRecord *CC_THISCALL First(int32_t row) = 0; /* slot 1 */
    virtual ObjectRecord *CC_THISCALL Next() = 0;             /* slot 2 */
};

} /* namespace engine::gfxengine::drawobjects */

#endif
