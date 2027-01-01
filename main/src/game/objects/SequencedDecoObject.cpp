/*
 * game/objects/SequencedDecoObject.cpp - the frame walk of the decorative objects with a sequence (SequencedDecoObject.hpp).
 */
#include "msvc6.h"
#include "game/objects/SequencedDecoObject.hpp"
#include "game/CGameClock.hpp"

namespace game::simulation {

void SequencedDecoObject::AdvanceAnimation(bool running)
{
    const uint32_t now = static_cast<uint32_t>(game::CGameClock::Instance().GetTick());
    const uint32_t delta = now - lastStepTick;
    lastStepTick = now;
    if (delta != 0 && running)
        animationFrame = static_cast<uint8_t>((static_cast<uint32_t>(animationFrame) + delta) % frameCount);
}

}
