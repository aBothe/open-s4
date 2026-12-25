/*
 * CEffectsDrawInterp.cpp - the draw handler of 0x4A2A90 (the kind is not named yet; the handler's table entry is not read).
 * The helpers are local copies of the ones in CEffectsDraw.cpp, which are in that file's anonymous namespace.
 */
#include "s4.h"
#include "game/CEffects.hpp"
#include "game/CEffectsDrawInterp.hpp"
#include "resources/CGfxManager.hpp"

namespace game {

namespace {

/* the graphics manager object (the global at 0xA32A1C, read before each call as the original does) */
resources::CGfxManager *InterpGfxManager()
{
    return resources::CGfxManager::Current();
}

/* the output's float at byte offset `offset` (the position words of the record) */
void StoreFloatAt(uint8_t *o, uint32_t offset, int32_t value)
{
    *reinterpret_cast<float *>(o + offset) = static_cast<float>(value);
}

/* 0x4A2A90 (fastcall; ret 4). The original order: the frame is (frameTicks + age) % frameCount (unsigned, the remainder is the
   frame), GfxGetResourceImage(out, id, direction, frame), flag 0x80, then the position: the age is clamped to spanOrLevel (signed);
   when the span and the clamped age are above 0 the position is screen + (target - screen) * age / span (signed, 32-bit wrap in the
   product as imul does), else the screen position itself; byte 0xC0 at +0x2C9 in both cases. */
void DrawInterpolated(const CEffects::Entry &e, uint8_t *o, uint32_t age)
{
    const uint32_t frame = (static_cast<uint32_t>(e.frameTicks) + age) % static_cast<uint32_t>(e.frameCount);
    S4R_GfxGetResourceImage(InterpGfxManager(), reinterpret_cast<uintptr_t *>(o), e.id, e.direction, frame);
    o[0x2C8] = 0x80;

    const int32_t span = static_cast<int32_t>(e.spanOrLevel);
    int32_t t = static_cast<int32_t>(age);
    if (t > span)
        t = span;

    if (span > 0 && t > 0) {
        const uint32_t dx = static_cast<uint32_t>(e.targetScreenX) - static_cast<uint32_t>(e.screenX);
        const int32_t stepX = static_cast<int32_t>(dx * static_cast<uint32_t>(t));
        const int32_t x = static_cast<int32_t>(static_cast<uint32_t>(stepX / span) + static_cast<uint32_t>(e.screenX));

        const uint32_t dy = static_cast<uint32_t>(e.targetScreenY) - static_cast<uint32_t>(e.screenY);
        const int32_t stepY = static_cast<int32_t>(dy * static_cast<uint32_t>(t));
        const int32_t y = static_cast<int32_t>(static_cast<uint32_t>(stepY / span) + static_cast<uint32_t>(e.screenY));

        o[0x2C9] = 0xC0;
        StoreFloatAt(o, 0x2B8u, x);
        StoreFloatAt(o, 0x2BCu, y);
    } else {
        o[0x2C9] = 0xC0;
        StoreFloatAt(o, 0x2B8u, e.screenX);
        StoreFloatAt(o, 0x2BCu, e.screenY);
    }
}

} /* namespace */

} /* namespace game */

/* hook entry point: fastcall, the entry in ecx, the output in edx, the age on the stack (ret 4) */
void CC_FASTCALL S4R_CEffects_Draw_Interp_4A2A90(game::CEffects::Entry *self, void *out, uint32_t age)
{
    game::DrawInterpolated(*self, static_cast<uint8_t *>(out), age);
    S4R_NO_TAIL_JUMP();
}
