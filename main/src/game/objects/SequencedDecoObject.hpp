/* game/objects/SequencedDecoObject.hpp - the fields +0x48 to +0x4B that CDecoObject, CHive, CMushroom, CPlant, CShadowHerb and
   CTree share (CStone ends at 0x48). The original has no such class: it adds no virtual slot. */
#ifndef S4R_SEQUENCEDDECOOBJECT_HPP
#define S4R_SEQUENCEDDECOOBJECT_HPP

#include <stdint.h>
#include <stddef.h>
#include "game/objects/IDecoObject.hpp"

namespace game::simulation {

class SequencedDecoObject : public IDecoObject {
public:
    using IDecoObject::IDecoObject;

    /* the frame advances by the ticks since the last step, unless the object holds it */
    void AdvanceAnimation(bool running);
    bool IsPingPong() const { return stage == 1; }
    /* adds to a tick counter of a derived class (unsigned add, as the original) and returns the new value for the signed
       compares */
    static int32_t AddToCounter(int32_t &counter, uint32_t add)
    {
        counter = static_cast<int32_t>(static_cast<uint32_t>(counter) + add);
        return counter;
    }

    uint8_t playingForward; /* +0x48: StepAndDraw clears it at the top of the ping-pong and sets it at the bottom */
    uint8_t stage;          /* +0x49: the growth stage of trees, plants, mushrooms, herbs and hives; on a plain deco object the value 1 selects the ping-pong walk (IsPingPong) */
    uint8_t frameCount;     /* +0x4A: the frame count of the job (the low byte of S4R_GfxObjectFrames); the modulo of the frame walk */
    uint8_t byte4B;         /* +0x4B: a byte the debug dump writes between frameCount and lastTick (CPlant.cpp) */
};

static_assert(sizeof(SequencedDecoObject) == 0x4C, "SequencedDecoObject size");
static_assert(offsetof(SequencedDecoObject, playingForward) == 0x48, "playingForward");
static_assert(offsetof(SequencedDecoObject, stage) == 0x49, "stage");
static_assert(offsetof(SequencedDecoObject, frameCount) == 0x4A, "frameCount");
static_assert(offsetof(SequencedDecoObject, byte4B) == 0x4B, "byte4B");

}

#endif
