/*
 * RebuiltGfxEngine.hpp - the layout of the engine object that IGfxEngine (GfxEngine.dll) makes in its constructor
 * 0x18C04F80 and that InitEngine (0x18C05220), the software probe (0x18C078B0) and the render object setup (0x18C0F5F0)
 * work on. The object is the one IGfxEngine::Current() points to (g_pGfxEngine, 0xA32A08).
 *
 * Reconstructed from the listings (docs\InitEngine-chain.asm.txt). The constructor writes +0x00, +0x04, +0x0C (-1),
 * +0x08 (0), +0x14..+0x18 (bytes, 0), +0x1C, +0x20 (dwords, 0); InitEngine and the probe write +0x15..+0x18, +0x1C,
 * +0x20 and read +0x24. No writer of +0x24 is in the chain (it is set outside GfxEngine's init path, or by the
 * hardware object check that is not rebuilt yet). The constructor stores no vtable pointer at +0x00: the object is
 * not polymorphic, and the class IGfxEngine has no data members, so the cast is the layout. The total size is not
 * known (no allocation site of the object is in the chain), so no sizeof is asserted.
 *
 * Names: the four dwords at +0x00..+0x0C are not named (the code never reads them); the byte fields are named after
 * what they hold in InitEngine.
 */
#ifndef S4R_ENGINE_GFXENGINE_REBUILTGFXENGINE_HPP
#define S4R_ENGINE_GFXENGINE_REBUILTGFXENGINE_HPP

#include <stddef.h>
#include "msvc6.h"
#include "engine/IGfxEngine.hpp"

namespace engine::gfxengine {

struct RebuiltGfxEngine {
    int32_t  unk00;             /* +0x00 constructor: -1 (never read by the rebuilt code) */
    int32_t  unk04;             /* +0x04 constructor: -1 */
    int32_t  unk08;             /* +0x08 constructor: 0 */
    int32_t  unk0C;             /* +0x0C constructor: -1 */
    uint8_t  unk10[4];          /* +0x10 not written by the chain */
    uint8_t  renderSetupFlag;   /* +0x14 constructor: 0 (not read by the chain) */
    uint8_t  renderFlag;        /* +0x15 set to 1 when the hardware or the software error code is 0 */
    uint8_t  mmxAllowed;        /* +0x16 InitEngine: the mmx argument; nonzero = the software probe runs */
    uint8_t  hwAvailable;       /* +0x17 InitEngine: hardware rendering is possible (0 with isNT4) */
    uint8_t  swAvailable;       /* +0x18 InitEngine: software rendering is possible (0 without mmx) */
    uint8_t  unk19[3];          /* +0x19 not written by the chain */
    uint32_t hwError;           /* +0x1C hardware error code: 0x17 with isNT4, else from IsHardwareRenderingAvailable */
    uint32_t swError;           /* +0x20 software error code: 0x16 without mmx, else the probe's result */
    uint8_t  hwObjectPossible;  /* +0x24 hardware object rendering is possible (read by InitEngine) */
};

static_assert(offsetof(RebuiltGfxEngine, unk00) == 0x00, "RebuiltGfxEngine::unk00");
static_assert(offsetof(RebuiltGfxEngine, unk0C) == 0x0C, "RebuiltGfxEngine::unk0C");
static_assert(offsetof(RebuiltGfxEngine, renderSetupFlag) == 0x14, "RebuiltGfxEngine::renderSetupFlag");
static_assert(offsetof(RebuiltGfxEngine, renderFlag) == 0x15, "RebuiltGfxEngine::renderFlag");
static_assert(offsetof(RebuiltGfxEngine, mmxAllowed) == 0x16, "RebuiltGfxEngine::mmxAllowed");
static_assert(offsetof(RebuiltGfxEngine, hwAvailable) == 0x17, "RebuiltGfxEngine::hwAvailable");
static_assert(offsetof(RebuiltGfxEngine, swAvailable) == 0x18, "RebuiltGfxEngine::swAvailable");
static_assert(offsetof(RebuiltGfxEngine, hwError) == 0x1C, "RebuiltGfxEngine::hwError");
static_assert(offsetof(RebuiltGfxEngine, swError) == 0x20, "RebuiltGfxEngine::swError");
static_assert(offsetof(RebuiltGfxEngine, hwObjectPossible) == 0x24, "RebuiltGfxEngine::hwObjectPossible");
/* the game allocates the object with game_new(0x28) (S4R_InitGfxEngine, CGameStateHandler_Render.cpp) */
static_assert(sizeof(RebuiltGfxEngine) == 0x28, "RebuiltGfxEngine size (game_new(0x28) in the original)");

/* the engine object of the game (the IGfxEngine instance the interface methods are called on) */
inline RebuiltGfxEngine *Engine(IGfxEngine *self) { return reinterpret_cast<RebuiltGfxEngine *>(self); }

/* 0x18C04F80: the constructor IGfxEngine::IGfxEngine (thiscall, ret 0, returns this). Makes the fields above valid
 * and clears the DirectDraw global (0x18C40958) and its flag (0x18C40954). Defined in RebuiltGfxEngine.cpp. */
IGfxEngine *S4R_IGfxEngine_Ctor(IGfxEngine *self);

} /* namespace engine::gfxengine */

#endif
