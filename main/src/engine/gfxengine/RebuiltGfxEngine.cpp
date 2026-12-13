/*
 * RebuiltGfxEngine.cpp - 0x18C04F80 (rebuilt): the constructor of the engine object (IGfxEngine::IGfxEngine), a
 * thiscall with no arguments that returns this (ret 0). Ported from the listing in docs\InitEngine-chain.asm.txt.
 */
#include "s4.h"
#include "engine/gfxengine/RebuiltGfxEngine.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"

namespace engine::gfxengine {

IGfxEngine *S4R_IGfxEngine_Ctor(IGfxEngine *self)
{
    RebuiltGfxEngine *e = Engine(self);
    e->unk00 = -1;
    e->unk04 = -1;
    e->unk0C = -1;
    e->unk08 = 0;

    /* the DirectDraw global and its flag are cleared (no DirectDraw object exists before the engine is made) */
    GAME_VAR(uint8_t, 0x18C40954) = 0;
    DirectDrawGlobal() = NULL;

    e->hwError = 0;
    e->swError = 0;
    e->renderSetupFlag = 0;
    e->renderFlag = 0;
    e->mmxAllowed = 0;
    e->hwAvailable = 0;
    e->swAvailable = 0;

    GFX_TRACE("GFX ENGINE: Engine object successfully created.");
    return self;
}

} /* namespace engine::gfxengine */
